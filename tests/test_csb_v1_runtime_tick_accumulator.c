/*
 * test_csb_v1_runtime_tick_accumulator.c
 *
 * Narrow CSB V1 post-handoff runtime tick regression.  This does not claim
 * broad CSB playability; it proves the runtime clock boundary can advance
 * source-locked 55ms game-time quanta from accumulated frame deltas.
 *
 * Source-lock:
 *   ReDMCSB TIMELINE.C F0235 lines 702-708 compares event time with
 *   G0313_ul_GameTime.
 *   ReDMCSB COMMAND.C F0380 lines 2383-2429 toggles
 *   G0301_B_GameTimeTicking for freeze/unfreeze commands.
 */

#include "csb_v1_runtime_pc34_compat.h"
#include "csb_v1_boot.h"
#include "csb_v1_save_load_pc34_compat.h"
#include "dm1_v1_action_xp_graphic560_pc34_compat.h"
#include "dm1_v1_spell_casting_pc34_compat.h"
#include "dm1_v1_creature_ai_behavior_pc34_compat.h"
#include "dm1_v1_group_active_state_pc34_compat.h"
#include "dm1_v1_creature_render_pc34_compat.h"
#include "dm1_v1_sensor_trigger_pc34_compat.h"
#include "dm1_v1_dungeon_thing_data_pc34_compat.h"
#include "csb_v1_teleporter_rotation_runtime_pc34_compat.h"
#include "csb_v1_dungeon_loader_pc34_compat.h"
#include "memory_combat_pc34_compat.h"
#include "memory_runtime_dynamics_pc34_compat.h"
#include "memory_creature_ai_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int passed;
static int failed;

/* F0209 now consumes F0228's primary-direction RNG draw before these tests'
 * older downstream seed scenarios. Seed with the LCG predecessor to retain
 * the requested post-F0228 state while keeping the source draw observable. */
static uint32_t test_c38_seed_before_f0228(uint32_t post_direction_seed)
{
    return (post_direction_seed - 11u) * UINT32_C(0x697e59a5);
}

static int test_source_random(uint32_t *seed, int modulus)
{
    *seed = *seed * UINT32_C(0xbb40e62d) + 11u;
    return (int)(((*seed >> 8) & 0xffffu) % (uint32_t)modulus);
}

#define CHECK(cond, msg) do { \
    if (cond) { passed++; printf("  PASS: %s\n", msg); } \
    else { failed++; printf("  FAIL: %s\n", msg); } \
} while (0)

static uint16_t test_read_le16(const uint8_t *b, size_t off)
{
    return (uint16_t)(((uint16_t)b[off]) |
                      ((uint16_t)b[off + 1u] << 8));
}

static void test_write_le16(uint8_t *b, size_t off, uint16_t v)
{
    b[off] = (uint8_t)(v & 0xFFu);
    b[off + 1u] = (uint8_t)((v >> 8) & 0xFFu);
}

static void test_write_le32(uint8_t *b, size_t off, uint32_t v)
{
    b[off + 0u] = (uint8_t)(v & 0xFFu);
    b[off + 1u] = (uint8_t)((v >> 8) & 0xFFu);
    b[off + 2u] = (uint8_t)((v >> 16) & 0xFFu);
    b[off + 3u] = (uint8_t)((v >> 24) & 0xFFu);
}

static uint32_t test_fnv1a32_bytes(const uint8_t *bytes, size_t size)
{
    uint32_t hash = 2166136261u;
    size_t i;
    for (i = 0u; i < size; ++i) {
        hash ^= bytes[i];
        hash *= 16777619u;
    }
    return hash;
}

static void test_write_appended_expool_tail(uint8_t *tail,
                                            uint32_t record_id)
{
    uint32_t hash = record_id * 0xbb40e62du;
    uint32_t hashi = 32u + (hash >> 27);

    memset(tail, 0, CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES);
    test_write_le16(tail, 2u, 4u);
    test_write_le32(tail, hashi * 4u, 1u);
    test_write_le32(tail, 1u * 4u, 0u);
    test_write_le32(tail, 2u * 4u, record_id);
    tail[3u * 4u + 0u] = 0x71u;
    tail[3u * 4u + 1u] = 0x72u;
    tail[3u * 4u + 2u] = 0x73u;
    tail[3u * 4u + 3u] = 0x74u;
    tail[4u * 4u + 0u] = 0x81u;
    tail[4u * 4u + 1u] = 0x82u;
    tail[4u * 4u + 2u] = 0x83u;
    tail[4u * 4u + 3u] = 0x84u;
}

static void test_write_appended_dsa_tracing_tail(uint8_t *tail)
{
    const uint32_t record_id = CSB_V1_CSBWIN_DSA_TRACING_RECORD_ID;
    const uint32_t hash = record_id * 0xbb40e62du;
    const uint32_t bucket = 32u + (hash >> 27);

    memset(tail, 0, CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES);
    test_write_le16(tail, 2u, 10u);
    test_write_le32(tail, bucket * 4u, 1u);
    test_write_le32(tail, 2u * 4u, record_id);
    test_write_le32(tail, 3u * 4u, 0x80000001u);
    test_write_le32(tail, 4u * 4u, 0x00000002u);
    test_write_le32(tail, 10u * 4u, 0x00000080u);
}

static uint16_t test_scramble_block(uint8_t *buf, uint16_t initial_hash,
                                    uint16_t numword)
{
    uint16_t d7 = initial_hash;
    uint16_t d6 = numword;
    uint16_t d5 = initial_hash;
    size_t i;
    for (i = 0u; i < numword; ++i) {
        size_t off = i * 2u;
        uint16_t w = test_read_le16(buf, off);
        d5 = (uint16_t)(d5 + w);
        w = (uint16_t)(w ^ d7);
        buf[off + 0u] = (uint8_t)(w & 0xFFu);
        buf[off + 1u] = (uint8_t)((w >> 8) & 0xFFu);
        d5 = (uint16_t)(d5 + w);
        d7 = (uint16_t)(d7 + d6);
        d6 = (uint16_t)(d6 - 1u);
    }
    return d5;
}

static void test_build_csbwin_header(uint8_t *buf,
                                     const uint8_t *public_bytes_256)
{
    uint16_t d5 = 0u;
    size_t i;
    memset(buf, 0, CSB_V1_CSBWIN_BLOCK1_BYTES);
    memcpy(buf + 256u, public_bytes_256, 256u);
    for (i = 0u; i < 128u; ++i) {
        d5 = (uint16_t)(d5 + test_read_le16(buf + 256u, i * 2u));
    }
    test_write_le16(buf, 254u, d5);
    test_scramble_block(buf + 256u, 0u, 128u);
}

static void test_write_csbwin_champion(uint8_t *record,
                                       const char *name,
                                       const char *title,
                                       uint16_t slot0)
{
    size_t i;
    memset(record, 0, 800u);
    memcpy(record + 0u, name, strlen(name) < 8u ? strlen(name) : 8u);
    memcpy(record + 8u, title, strlen(title) < 16u ? strlen(title) : 16u);
    record[28u] = 2u;
    record[29u] = 3u;
    test_write_le16(record, 24u, 0x2468u);
    record[30u] = 0x30u;
    record[31u] = 0x31u;
    record[32u] = 5u;
    record[33u] = 0x33u;
    record[34u] = 96;
    record[35u] = 102;
    record[36u] = 108;
    record[37u] = 114;
    record[40u] = 1u;
    record[41u] = 23u;
    record[42u] = 4u;
    record[43u] = 0x43u;
    test_write_le16(record, 44u, 0xFFF0u);
    test_write_le16(record, 46u, 0x0011u);
    test_write_le16(record, 48u, 0x1234u);
    test_write_le16(record, 50u, 0x00A5u);
    test_write_le16(record, 52u, 321u);
    test_write_le16(record, 54u, 456u);
    test_write_le16(record, 56u, 1234u);
    test_write_le16(record, 58u, 2345u);
    test_write_le16(record, 60u, 67u);
    test_write_le16(record, 62u, 89u);
    test_write_le16(record, 66u, 1500u);
    test_write_le16(record, 68u, 1600u);
    for (i = 0u; i < 7u; ++i) {
        record[70u + i * 3u + 0u] = (uint8_t)(90u + i);
        record[70u + i * 3u + 1u] = (uint8_t)(50u + i);
        record[70u + i * 3u + 2u] = (uint8_t)(10u + i);
    }
    for (i = 0u; i < 20u; ++i) {
        test_write_le16(record, 92u + i * 6u, (uint16_t)(0x0100u + i));
        test_write_le32(record, 92u + i * 6u + 2u, 0x10000000u + (uint32_t)i);
    }
    test_write_le16(record, 92u + 0u * 6u, 0u);
    test_write_le32(record, 92u + 0u * 6u + 2u, 2000u);
    test_write_le16(record, 92u + 7u * 6u, 1000u);
    test_write_le32(record, 92u + 7u * 6u + 2u, 8000u);
    for (i = 0u; i < 30u; ++i) {
        test_write_le16(record, 212u + i * 2u, (uint16_t)(slot0 + i));
    }
    test_write_le16(record, 272u, 777u);
    test_write_le16(record, 274u, 88u);
    test_write_le32(record, 276u, 0xCAFEBABEu);
    test_write_le16(record, 280u, 0xBEEFu);
    test_write_le16(record, 282u, 0x0042u);
    test_write_le16(record, 284u, 0x0055u);
    for (i = 0u; i < 464u; ++i) {
        record[336u + i] = (uint8_t)(0x80u + (uint8_t)(i & 0x3fu));
    }
}

static void test_write_csbwin_character_tail(uint8_t *characters)
{
    uint8_t *tail = characters + 3200u;
    test_write_le16(tail, 0u, 0x0123u);
    test_write_le16(tail, 4u, 0x0022u);
    test_write_le16(tail, 6u, 0x0033u);
    test_write_le16(tail, 8u, 0x0044u);
}

static void test_write_csbwin_item16(uint8_t *record,
                                     uint16_t monster_index,
                                     uint8_t base)
{
    int i;
    test_write_le16(record, 0u, monster_index);
    for (i = 2; i < 16; ++i) {
        record[i] = (uint8_t)(base + (uint8_t)(i - 2));
    }
}

static void test_write_csbwin_timer(uint8_t *record,
                                    uint32_t time,
                                    uint8_t function,
                                    uint16_t sequence,
                                    uint8_t level)
{
    test_write_le32(record, 0u, time);
    record[4u] = function;
    record[5u] = 0xA5u;
    record[6u] = 0x06u;
    test_write_le16(record, 10u, sequence);
    record[12u] = level;
}

static size_t test_build_full_csbwin_resume_fixture(uint8_t *buf,
                                                    size_t capacity,
                                                    int corrupt_timer_queue)
{
    enum {
        MAX_ITEM16 = 2,
        MAX_TIMERS = 3,
        TIMER_RECORD_SIZE = 16,
        ITEM16_SIZE = MAX_ITEM16 * 16,
        CHARACTER_SIZE = 3328,
        TIMER_SIZE = MAX_TIMERS * TIMER_RECORD_SIZE,
        TIMER_QUEUE_SIZE = MAX_TIMERS * 2
    };
    const size_t total = CSB_V1_CSBWIN_BLOCK1_BYTES + 128u +
                         ITEM16_SIZE + CHARACTER_SIZE + TIMER_SIZE +
                         TIMER_QUEUE_SIZE;
    uint8_t public_bytes[256];
    uint8_t block2[128];
    size_t off;
    uint16_t block2_checksum;
    uint16_t item16_checksum;
    uint16_t character_checksum;
    uint16_t timers_checksum;
    uint16_t timer_queue_checksum;
    size_t tail_i;

    if (capacity < total) return 0u;
    memset(buf, 0, total);
    memset(public_bytes, 0, sizeof(public_bytes));
    memset(block2, 0, sizeof(block2));

    test_write_le32(block2, 0u, 0x01020304u);
    test_write_le32(block2, 4u, 0xA0B0C0D0u);
    test_write_le16(block2, 8u, 0x4321u);
    test_write_le16(block2, 10u, 2u);
    test_write_le16(block2, 12u, 12u);
    test_write_le16(block2, 14u, 7u);
    test_write_le16(block2, 16u, 3u);
    test_write_le16(block2, 18u, 4u);
    test_write_le16(block2, 20u, 1u);
    test_write_le16(block2, 22u, 0u);
    /* Source-lock: CSBWin SaveGame.cpp:1791-1792 restores NumTimer as the
     * active TimerQueue prefix length and MaxTimers as the fixed slot pool;
     * this fixture activates all three pool slots so the runtime handoff
     * materializes three live events. */
    test_write_le16(block2, 24u, 3u);
    test_write_le16(block2, 26u, 3u);
    test_write_le16(block2, 28u, MAX_TIMERS);
    test_write_le16(block2, 30u, 6u);
    test_write_le32(block2, 32u, 0x11121314u);
    test_write_le32(block2, 36u, 0x21222324u);
    test_write_le16(block2, 40u, 7u);
    test_write_le16(block2, 46u, MAX_ITEM16);
    test_write_le16(block2, 48u, 0x1357u);

    off = CSB_V1_CSBWIN_BLOCK1_BYTES;
    memcpy(buf + off, block2, sizeof(block2));
    block2_checksum = test_scramble_block(buf + off, 0x1111u, 64u);
    off += sizeof(block2);

    test_write_csbwin_item16(buf + off, 0x1234u, 0x20u);
    test_write_csbwin_item16(buf + off + 16u, 0x5678u, 0x40u);
    item16_checksum = test_scramble_block(buf + off, 0x2222u,
                                          (uint16_t)(ITEM16_SIZE / 2));
    off += ITEM16_SIZE;

    test_write_csbwin_champion(buf + off, "TIGGY", "APPRENTICE", 0x2200u);
    test_write_csbwin_champion(buf + off + 800u, "BORIS", "WIZARD", 0x3300u);
    test_write_csbwin_character_tail(buf + off);
    character_checksum = test_scramble_block(buf + off, 0x3333u,
                                             (uint16_t)(CHARACTER_SIZE / 2));
    off += CHARACTER_SIZE;

    test_write_csbwin_timer(buf + off, 0x01020304u, 70u, 0x2222u, 5u);
    test_write_csbwin_timer(buf + off + 16u, 0x11121314u, 78u, 0x3333u, 6u);
    test_write_csbwin_timer(buf + off + 32u, 0x21222324u, 49u, 0x4444u, 7u);
    timers_checksum = test_scramble_block(buf + off, 0x4444u,
                                          (uint16_t)(TIMER_SIZE / 2));
    off += TIMER_SIZE;

    /* Source-lock: CSBWin Timer.cpp CheckTimers:885-906 asserts a min-heap
     * over the active TimerQueue prefix, so a real save stores the
     * smallest-time active timer at queue[0].  With times
     * 0x01020304 < 0x11121314 < 0x21222324 the heap order is [0,2,1];
     * the previous [2,0,1] ordering is one no original save can contain
     * (same correction as tests/csbwin_resume_fixture.c in 8b08850cd). */
    test_write_le16(buf + off, 0u, 0u);
    test_write_le16(buf + off, 2u, 2u);
    test_write_le16(buf + off, 4u, 1u);
    timer_queue_checksum = test_scramble_block(buf + off, 0x5555u,
                                               (uint16_t)(TIMER_QUEUE_SIZE / 2));
    if (corrupt_timer_queue) {
        size_t corrupt_i;
        for (corrupt_i = 0u; corrupt_i < TIMER_QUEUE_SIZE; ++corrupt_i) {
            buf[off + corrupt_i] ^= (uint8_t)(0x5Au + corrupt_i);
        }
    }
    off += TIMER_QUEUE_SIZE;

    public_bytes[CSB_V1_CSBWIN_512_OFF_USELESS] = 1u;
    public_bytes[CSB_V1_CSBWIN_512_OFF_FORMAT_ID] =
        (uint8_t)CSB_V1_FORMAT_DM_AMIGA_36_PC_CSB;
    public_bytes[CSB_V1_CSBWIN_512_OFF_SAVE_AND_PLAY] = 1u;
    test_write_le32(public_bytes, CSB_V1_CSBWIN_512_OFF_GAME_ID, 0x2468ACE0u);
    public_bytes[300u - 256u] = 0x04u;
    public_bytes[301u - 256u] = 0x01u;
    test_write_le32(public_bytes, 308u - 256u, 0x10203040u);
    test_write_le16(public_bytes, 312u - 256u, 0x1111u);
    test_write_le16(public_bytes, 314u - 256u, 0x2222u);
    test_write_le16(public_bytes, 316u - 256u, 0x3333u);
    test_write_le16(public_bytes, 318u - 256u, 0x4444u);
    test_write_le16(public_bytes, 320u - 256u, 0x5555u);
    test_write_le16(public_bytes, 344u - 256u, block2_checksum);
    test_write_le16(public_bytes, 346u - 256u, item16_checksum);
    test_write_le16(public_bytes, 348u - 256u, character_checksum);
    test_write_le16(public_bytes, 350u - 256u, timers_checksum);
    test_write_le16(public_bytes, 352u - 256u, timer_queue_checksum);
    for (tail_i = 0u; tail_i < 132u; ++tail_i) {
        public_bytes[380u - 256u + tail_i] =
            (uint8_t)(0x40u + (tail_i & 0x3Fu));
    }

    test_build_csbwin_header(buf, public_bytes);
    return off;
}

static uint32_t test_extended_checksum(const uint8_t *bytes, size_t size,
                                       uint32_t initial)
{
    uint32_t result = initial;
    size_t i;
    for (i = 0u; i < size; ++i) {
        result = result * 0xbb40e62du + 11u + (uint32_t)bytes[i];
    }
    return result;
}

static size_t test_build_csbwin_extended_prefix(uint8_t *buf, size_t capacity)
{
    size_t offset = 512u;
    size_t dsa_start;
    size_t i;

    if (!buf || capacity < 660u) return 0u;
    memset(buf, 0, 660u);
    memcpy(buf, " Extended Features ", 19u);
    buf[36u] = (uint8_t)'Z';
    buf[37u] = 0x01u; /* LevelDSAInfoPresent */
    test_write_le16(buf, 38u, 1u);
    test_write_le32(buf, 44u, 4u);
    test_write_le32(buf, 48u, 99u);
    test_write_le32(buf, 64u, 0xA5u);
    test_write_le32(buf, 32u, 0u);
    test_write_le32(buf, 32u, test_extended_checksum(buf, 512u, 0u));

    dsa_start = offset;
    test_write_le32(buf, offset, 7u); offset += 4u;
    for (i = 0u; i < 80u; ++i) buf[offset + i] = (uint8_t)('A' + (i % 3u));
    offset += 80u;
    test_write_le32(buf, offset, 3u); offset += 4u;
    test_write_le32(buf, offset, 1u); offset += 4u;
    test_write_le32(buf, offset, 9u); offset += 4u;
    test_write_le32(buf, offset, 2u); offset += 4u;
    test_write_le32(buf, offset, 0u); offset += 4u;
    test_write_le32(buf, offset, 1u); offset += 4u;
    test_write_le32(buf, offset, 1u); offset += 4u;
    test_write_le32(buf, offset, 1u); offset += 4u;
    test_write_le32(buf, offset, 3u); offset += 4u;
    test_write_le32(buf, offset, 2u); offset += 4u;
    test_write_le16(buf, offset, 0x1234u); offset += 2u;
    test_write_le16(buf, offset, 0xabcdu); offset += 2u;
    test_write_le32(buf, offset,
                    test_extended_checksum(buf + dsa_start,
                                           offset - dsa_start, 0xffffu));
    offset += 4u;
    memcpy(buf + offset, "CSB!", 4u); offset += 4u;
    buf[offset++] = 3u; buf[offset++] = 2u; buf[offset++] = 7u;
    buf[offset++] = 63u; buf[offset++] = 31u; buf[offset++] = 9u;
    buf[offset++] = 0xffu; buf[offset++] = 0xffu; buf[offset++] = 0xffu;
    return offset;
}

static void test_subquantum_frame_slices_fire_one_tick(void)
{
    CSB_V1_RuntimeProfile profile;

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;

    csb_v1_runtime_tick(&profile, 16U);
    csb_v1_runtime_tick(&profile, 16U);
    CHECK(profile.total_play_ms == 32U,
          "two subquantum frame slices accumulate wall time");
    CHECK(profile.tick_count == 0U,
          "no V1 tick fires before the 55ms quantum");
    CHECK(csb_v1_runtime_tick_due(&profile, 0U) == 0,
          "tick_due reports false below the 55ms boundary");

    csb_v1_runtime_tick(&profile, 23U);
    CHECK(profile.total_play_ms == 55U,
          "16+16+23ms reaches one exact V1 quantum");
    CHECK(profile.tick_count == 1U,
          "one V1 tick fires from accumulated subquantum slices");
    CHECK(profile.game_time == 1U,
          "game_time advances once with the fired V1 tick");
    CHECK(profile.game_ticks == CSB_V1_TICK_MS_NOMINAL,
          "game_ticks records one nominal 55ms tick");
    CHECK(profile.chaos_magic.spell_grid_version == 1U,
          "chaos spell grid advances with the fired tick");
    CHECK(csb_v1_runtime_tick_due(&profile, 0U) == 0,
          "tick_due is false immediately after the due tick is consumed");
}

static void test_multi_quantum_tick_and_due_probe(void)
{
    CSB_V1_RuntimeProfile profile;

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;

    csb_v1_runtime_tick(&profile, CSB_V1_TICK_MS_NOMINAL * 3U + 10U);
    CHECK(profile.total_play_ms == 175U,
          "multi-quantum dt preserves the residual wall time");
    CHECK(profile.tick_count == 3U,
          "multi-quantum dt fires three V1 ticks");
    CHECK(profile.game_time == 3U,
          "game_time matches the three fired ticks");
    CHECK(profile.game_ticks == CSB_V1_TICK_MS_NOMINAL * 3U,
          "game_ticks records three nominal quanta");
    CHECK(profile.chaos_magic.spell_grid_version == 3U,
          "chaos spell grid advances once per fired tick");
    CHECK(csb_v1_runtime_tick_due(&profile, 219U) == 0,
          "tick_due(now_ms) is false until the next 55ms boundary");
    CHECK(csb_v1_runtime_tick_due(&profile, 220U) == 1,
          "tick_due(now_ms) detects the next unconsumed boundary");
}

static void test_tick_v1_steps_exactly_once_and_honors_stop_states(void)
{
    CSB_V1_RuntimeProfile profile;

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "tick_v1 fires one deterministic V1 tick from a fresh runtime");
    CHECK(profile.total_play_ms == CSB_V1_TICK_MS_NOMINAL,
          "tick_v1 advances wall time by exactly one nominal quantum");
    CHECK(profile.tick_count == 1U,
          "tick_v1 increments tick_count exactly once");
    CHECK(profile.game_time == 1U,
          "tick_v1 increments game_time exactly once");

    profile.paused = 1;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 0,
          "tick_v1 is blocked while the runtime is paused");
    CHECK(profile.tick_count == 1U,
          "paused tick_v1 does not advance tick_count");
    CHECK(profile.total_play_ms == CSB_V1_TICK_MS_NOMINAL,
          "paused tick_v1 does not accumulate wall time");

    profile.paused = 0;
    profile.game_over = 1;
    csb_v1_runtime_tick(&profile, CSB_V1_TICK_MS_NOMINAL);
    CHECK(profile.tick_count == 1U,
          "game_over runtime_tick does not advance tick_count");
    CHECK(profile.total_play_ms == CSB_V1_TICK_MS_NOMINAL,
          "game_over runtime_tick does not accumulate wall time");
}

static void test_csb_f0320_wound_dirty_flag(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 20;
    profile.champion_pending_damage[0] = 3u;
    profile.champion_pending_wounds[0] = 4u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.Champions[0].CurrentHealth == 17 &&
          (profile.party_state.Champions[0].Wounds & 4u) &&
          (profile.party_state.Champions[0].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_WOUNDS),
          "F0320 marks surviving wounded champion for redraw");
    profile.party_state.Champions[0].Attributes = 0u;
    profile.champion_pending_wounds[0] = 8u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (profile.party_state.Champions[0].Wounds & 8u) &&
          !(profile.party_state.Champions[0].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_WOUNDS) &&
          profile.champion_pending_wounds[0] == 0u,
          "F0320 consumes wound-only pending state without marking redraw");
}

static void test_csb_f0320_damage_display_and_c12_priority(void)
{
    CSB_V1_RuntimeProfile p;
    int i;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 2;
    /* F0390 consumes MaximumDamageReceived during ordinary ticks. Resting
     * skips that independent pass, isolating the C12 handler. */
    p.csbwin_party_sleeping = 1;
    for (i = 0; i < 2; ++i) {
        p.party_state.Champions[i].CurrentHealth = 100;
        p.party_state.Champions[i].Direction = (uint8_t)(p.party_dir & 3);
        p.party_state.Champions[i].MaximumDamageReceived = 9;
        p.party_state.Champions[i].HideDamageReceivedEventIndex = -1;
        p.champion_pending_damage[i] = (uint16_t)(3 + i);
    }
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          p.champion_display_damage[0] == 3 && p.champion_display_damage[1] == 4,
          "F0320 retains each source damage number for F0623");
    for (i = 0; i < 5; ++i) (void)csb_v1_runtime_tick_v1(&p);
    CHECK(p.champion_display_damage[0] == 0 && p.champion_display_damage[1] == 0 &&
          p.party_state.Champions[0].HideDamageReceivedEventIndex == -1 &&
          p.party_state.Champions[1].HideDamageReceivedEventIndex == -1 &&
          p.party_state.Champions[1].MaximumDamageReceived == 9,
          "F0254 hides the priority champion without clearing combat facing damage");
}

static void test_csb_f0319_reassigns_dead_caster(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 3;
    profile.champion_count = 3;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.MagicCasterIndex = 1;
    profile.magic_caster_index = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[1].CurrentHealth = 1;
    profile.party_state.Champions[2].CurrentHealth = 100;
    profile.champion_pending_damage[1] = 2u;
    (void)csb_v1_runtime_tick_v1(&profile);
    CHECK(profile.party_state.Champions[1].CurrentHealth == 0 &&
          profile.party_state.MagicCasterIndex == 0 &&
          profile.magic_caster_index == 0 && profile.leader_index == 0 &&
          !profile.game_over,
          "F0319 selects the first living caster when the caster dies");
}

static void test_csb_f0319_death_clears_entry_and_faces_party(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *dead;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 2;
    profile.champion_count = 2;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_dir = 1;
    dead = &profile.party_state.Champions[0];
    dead->CurrentHealth = 1;
    dead->Direction = 3;
    dead->SymbolStep = 2;
    dead->Incantation[0] = 'a';
    dead->Incantation[1] = 'b';
    dead->MaximumDamageReceived = 7;
    profile.party_state.Champions[1].CurrentHealth = 100;
    profile.champion_pending_damage[0] = 2u;
    (void)csb_v1_runtime_tick_v1(&profile);
    CHECK(dead->CurrentHealth == 0 && dead->SymbolStep == 0 &&
          dead->Incantation[0] == 0 && dead->Incantation[1] == 'b' &&
          dead->Direction == 1 && dead->MaximumDamageReceived == 0,
          "F0319 clears the symbol entry and faces the party on death");
}

static void test_csb_f0002_final_damage_stops_clock(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 1;
    profile.party_state.Champions[0].Load = 42u;
    profile.champion_pending_damage[0] = 1u;
    profile.champion_count = 1;
    profile.game_time = 63u;
    profile.tick_count = 63u;
    profile.total_play_ms = 63u * CSB_V1_TICK_MS_NOMINAL;
    profile.pc34_party_scents.count = 2u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){ 1u, 2u, 0u, 24u };
    /* Multiple accumulated quanta must also stop at the fatal F0320. */
    csb_v1_runtime_tick(&profile, 3u * CSB_V1_TICK_MS_NOMINAL);
    CHECK(profile.game_over && profile.party_state.Champions[0].CurrentHealth == 0 &&
          profile.champion_pending_damage[0] == 0u,
          "F0002 applies fatal pending damage before exiting");
    CHECK(profile.game_time == 63u && profile.tick_count == 63u &&
          profile.pc34_party_scents.entries[0].strength == 24u,
          "F0002 does not advance G0313 or run F0331 after the final knockout");
    CHECK(profile.leader_index == 0 && profile.party_state.LeaderIndex == 0 &&
          profile.party_state.Champions[0].Load == 42u,
          "F0319 returns before F0368 on the final knockout");
}

static void test_csb_f0319_party_dead_without_leader(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.champion_count = 1;
    profile.party_state.LeaderIndex = -1;
    profile.leader_index = -1;
    profile.party_state.Champions[0].CurrentHealth = 1;
    profile.champion_pending_damage[0] = 1u;
    profile.game_time = 63u;
    profile.tick_count = 63u;
    (void)csb_v1_runtime_tick_v1(&profile);
    CHECK(profile.game_over && profile.party_state.Champions[0].CurrentHealth == 0 &&
          profile.game_time == 63u && profile.tick_count == 63u,
          "F0319 ends the party independently of the leader selector");

    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 2;
    profile.champion_count = 2;
    profile.party_state.LeaderIndex = -1;
    profile.leader_index = -1;
    profile.party_state.Champions[0].CurrentHealth = 1;
    profile.party_state.Champions[1].CurrentHealth = 100;
    profile.champion_pending_damage[0] = 1u;
    (void)csb_v1_runtime_tick_v1(&profile);
    CHECK(!profile.game_over && profile.party_state.Champions[1].CurrentHealth == 100,
          "F0319 preserves the party while any champion has health");
}

static void test_csb_freeze_life_clock(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    csb_v1_runtime_init(&profile, NULL);
    csb_v1_character_init_default(&party);
    party.FreezeLifeTicks = 2;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0 &&
          profile.csbwin_character_tail_freeze_life_timer == 2,
          "Freeze Life imports the native party timer");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.FreezeLifeTicks == 1 &&
          profile.csbwin_character_tail_freeze_life_timer == 1,
          "GAMELOOP ages the native Freeze Life timer once per tick");
    profile.paused = 1;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 0 &&
          profile.party_state.FreezeLifeTicks == 1,
          "Paused ticks preserve Freeze Life");
    profile.paused = 0;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.FreezeLifeTicks == 0 &&
          profile.csbwin_character_tail_freeze_life_timer == 0,
          "Freeze Life expires without unsigned underflow");
    profile.party_state.FreezeLifeTicks = 3;
    profile.game_over = 1;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 0 &&
          profile.party_state.FreezeLifeTicks == 3,
          "Terminal ticks preserve Freeze Life");
}

static void test_csb_f0331_needs_and_statistics(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *c;
    int i;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 3;
    for (i = 0; i < 3; ++i) {
        c = &profile.party_state.Champions[i];
        memset(c->Slots, 0xff, sizeof(c->Slots));
        c->CurrentHealth = 100;
        c->MaximumHealth = 200;
        c->CurrentStamina = 500;
        c->MaximumStamina = 512;
        c->CurrentMana = 0;
        c->MaximumMana = 80;
        c->Food = c->Water = 100;
        c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] = 50;
        c->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] = 60;
    }
    c = &profile.party_state.Champions[0];
    c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_MAX] = 52;
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 30;
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] = 10;
    profile.party_state.Champions[1].CurrentHealth = 0;
    CHECK(csb_v1_runtime_set_candidate_champion_ordinal(&profile, 3) == 0,
          "F0331 needs fixture marks the third champion as candidate");
    profile.game_time = 255u;
    profile.csbwin_last_party_move_time = 200u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          c->CurrentMana == 3 && c->CurrentStamina == 466 &&
          c->CurrentHealth == 102 && c->Food == 92 && c->Water == 96 &&
          c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] == 51 &&
          c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] == 27 &&
          (c->Attributes & (CSB_V1_CHAMPION_ATTRIBUTE_LOAD |
                            CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS)) ==
              (CSB_V1_CHAMPION_ATTRIBUTE_LOAD |
               CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS),
          "F0331 applies mana cost before stamina recovery, food, health and statistic drift");
    CHECK(profile.party_state.Champions[1].Food == 100 &&
          profile.party_state.Champions[2].Food == 100,
          "F0331 excludes dead and candidate champions");
    c->CurrentStamina = 0;
    c->CurrentMana = 0;
    c->CurrentHealth = 100;
    c->Food = c->Water = -600;
    profile.game_time = 383u;
    profile.csbwin_last_party_move_time = 383u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          c->CurrentHealth == 100 && c->CurrentStamina == 0 &&
          profile.champion_pending_damage[0] == 25u,
          "F0325 queues mana and starvation stamina overflow without immediate HP loss");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 && c->CurrentHealth == 75,
          "F0320 applies queued F0331 stamina damage on the next tick");
    csb_v1_runtime_cleanup(&profile);
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 1;
    c = &profile.party_state.Champions[0];
    memset(c->Slots, 0xff, sizeof(c->Slots));
    c->CurrentHealth = c->MaximumHealth = 100;
    profile.party_dir = 2;
    c->Direction = 0;
    c->MaximumDamageReceived = 9;
    c->Attributes = 0;
    profile.game_time = 447u;
    profile.csbwin_last_monster_attack_time = 400u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 && c->Direction == 0 &&
          c->MaximumDamageReceived == 0,
          "F0331 retains damage direction during the creature attack interval");
    c->MaximumDamageReceived = 9;
    c->DirectionMaximumDamageReceived = 3;
    profile.leader_index = -1;
    profile.game_time = 511u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 && c->Direction == 2 &&
          c->MaximumDamageReceived == 0 && (c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON),
          "F0331 restores party facing and marks the icon after the attack interval");
    csb_v1_runtime_cleanup(&profile);
}

static int find_queued_event_type(const CSB_V1_RuntimeProfile *profile, int type);
static void test_put_le16(uint8_t *buf, int offset, uint16_t value);

static void test_csb_f0304_throw_experience(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimePartyMirrorReceipt_PC34 receipt;
    CSB_V1_Champion *c;
    uint8_t raw[128] = { 0 };
    int projectile;
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 100;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, 25);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.game_time = 200;
    p.csbwin_last_monster_attack_time = 190;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = 0x12345678u;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->CurrentStamina = c->MaximumStamina = 100;
    c->SkillExperienceValid = 1;
    c->SkillExperience[1] = c->SkillExperience[10] = 490;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = (uint16_t)(THING_TYPE_JUNK << 10);
    CHECK(csb_v1_runtime_throw_action_hand(&p, 0, &projectile) == 1 &&
          c->SkillExperience[10] == 506 && c->SkillExperience[1] == 506 &&
          c->SkillTemporaryExperience[10] == 2 &&
          c->MaximumHealth >= 104 && c->MaximumStamina >= 104,
          "F0328 awards hidden THROW XP and applies ninja level-up before launch");
    {
        int c11 = c->EnableActionEventIndex;
        int c48 = -1;
        for (int i = 0; i < p.timeline_queue.maxEvents; ++i)
            if (p.timeline_queue.events[i].type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS)
                c48 = i;
        CHECK(c11 >= 0 && c48 > c11 &&
              p.timeline_queue.events[c11].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[c11].map_time) == p.game_time + 4,
              "F0328 schedules C11 before the first C48 and retains its four-tick lock");
    }
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 10, 5) == 1 &&
          c->SkillExperience[10] == 516 && c->SkillExperience[1] == 516 &&
          c->SkillTemporaryExperience[10] == 3,
          "F0407 awards its separate THROW XP after F0328");
    CHECK(csb_v1_runtime_party_mirror_receipt_from_profile_pc34(&p, &receipt) &&
          receipt.party.champions[0].skillExperience[1] == 516,
          "party mirror exposes native base-skill experience");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);

    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.game_time = 200;
    p.csbwin_last_monster_attack_time = 190;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = 0x12345678u;
    c = &p.party_state.Champions[0];
    c->SkillExperienceValid = 1;
    p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    memcpy(c->Name, "ARI", 4);
    c->SkillExperience[1] = c->SkillExperience[10] = 490;
    c->MaximumHealth = c->MaximumStamina = 100;
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] = 50;
    c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] = 50;
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 10, 8) == 1 &&
          c->SkillExperience[1] == 506 && c->MaximumHealth == 104 &&
          c->MaximumStamina == 104 &&
          c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] == 51 &&
          c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] == 52 &&
          p.csbwin_random_seed == 0xb0e7f6d6u,
          "F0304 level-up consumes the source RNG sequence and updates maxima");
    CHECK(p.skill_recently_upgraded[0][1] == 1 &&
          !p.skill_recently_upgraded[0][0] && !p.skill_recently_upgraded[0][2] &&
          !p.skill_recently_upgraded[1][1],
          "F0304 marks only the champion's upgraded base skill");
    CHECK(p.csb_party_text_rows_receipt.valid &&
          strcmp(p.csb_party_text_rows_receipt.rows[3],
                 "ARI JUST GAINED A NINJA LEVEL!") == 0 &&
          p.csb_party_text_row_colors[3] == 7,
          "F0304 publishes the source name and base skill in champion color");
    {
        CSB_V1_RuntimePartyTextRowsReceipt saved = p.csb_party_text_rows_receipt;
        p.csbwin_random_seed_valid = 0;
        c->SkillExperience[1] = c->SkillExperience[10] = 490;
        CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 10, 8) == -1 &&
              memcmp(&saved, &p.csb_party_text_rows_receipt, sizeof(saved)) == 0,
              "F0304 rejected award leaves C015 unchanged");
    }
    memset(p.skill_recently_upgraded, 0, sizeof(p.skill_recently_upgraded));
    c->SkillExperience[1] = c->SkillExperience[10] = 490;
    p.csbwin_random_seed_valid = 0;
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 10, 8) == -1 &&
          c->SkillExperience[1] == 490 && c->SkillExperience[10] == 490 &&
          !p.skill_recently_upgraded[0][1],
          "F0304 rejects an unresolvable level-up without partial XP or highlight");
    p.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    p.csbwin_random_seed_valid = 1;
    p.language_text_count = 65;
    p.language_text_offsets[63] = 0;
    p.language_text_offsets[64] = 5;
    memcpy(p.language_text_bytes, "Der \0 ist Ninja!",
           sizeof("Der \0 ist Ninja!"));
    c->SkillExperience[1] = c->SkillExperience[10] = 490;
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 10, 8) == 1 &&
          strcmp(p.csb_party_text_rows_receipt.rows[3], "Der ARI ist Ninja!") == 0 &&
          p.csb_party_text_row_colors[2] == 7 &&
          p.csb_party_text_row_colors[3] == 7,
          "F0304 uses selected C700 fragments and preserves scrolling colors");
    csb_v1_runtime_cleanup(&p);
}

/* MENU.C F0401 awards C14 on success or resistance, independently
 * of the action's G0497 award. CHAMPION.C F0304 also updates C02. */
static void test_csb_f0401_influence_experience(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    csb_v1_runtime_init(&p, NULL);
    p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 1;
    p.game_time = 200;
    p.csbwin_last_monster_attack_time = 0;
    c = &p.party_state.Champions[0];
    c->SkillExperienceValid = 1;
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 14, 35) == 1 &&
          c->SkillExperience[14] == 35 && c->SkillExperience[2] == 35,
          "F0401 CALM awards influence and priest base experience");
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 14, 17) == 1 &&
          c->SkillExperience[14] == 52 && c->SkillExperience[2] == 52,
          "F0401 resisted CALM awards half influence experience");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0330_c11_lifecycle(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    int event_index;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->EnableActionEventIndex = -1;
    c->ActionIndex = DM1_ACTION_PUNCH;
    c->ActionDefense = 20;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    c->Slots[12] = (uint16_t)((THING_TYPE_WEAPON << 10) | 3);
    CHECK(csb_v1_runtime_add_action_defense_pc34(&p, 0, DM1_ACTION_PUNCH) &&
          (int16_t)c->ActionDefense == 10,
          "F0391 adds signed G0495 action defense");
    CHECK(csb_v1_runtime_schedule_enable_action_pc34(&p, 0, 4),
          "F0330 creates C11");
    event_index = c->EnableActionEventIndex;
    CHECK(event_index >= 0 &&
          p.timeline_queue.events[event_index].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
          DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 4u &&
          (c->Attributes & 0x8008u) == 0x8008u,
          "F0330 records source owner, time and disabled attributes");
    CHECK(csb_v1_runtime_schedule_enable_action_pc34(&p, 0, 2),
          "F0330 replaces an earlier C11");
    event_index = c->EnableActionEventIndex;
    CHECK(event_index >= 0 &&
          DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 5u &&
          p.timeline_queue.eventCount == 1 &&
          csb_v1_runtime_mark_enable_action_slot_pc34(&p, 0, 2),
          "F0330 extends the prior deadline and F0259 records slot ordinal");
    for (int i = 0; i < 5; ++i) CHECK(csb_v1_runtime_tick_v1(&p),
                                      "C11 remains pending before its deadline");
    CHECK(c->EnableActionEventIndex >= 0 && c->ActionIndex == DM1_ACTION_PUNCH &&
          (int16_t)c->ActionDefense == 10,
          "C11 has not released action or defense early");
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          c->EnableActionEventIndex == -1 &&
          c->ActionIndex == CSB_V1_ACTION_NONE &&
          (int16_t)c->ActionDefense == 20 &&
          !(c->Attributes & 0x0008u) &&
          c->Slots[CSB_V1_SLOT_ACTION_HAND] ==
              (uint16_t)((THING_TYPE_WEAPON << 10) | 3) &&
          c->Slots[12] == THING_NONE,
          "F0253 restores defense and F0259 moves the quiver weapon");
    CHECK(csb_v1_runtime_tick_v1(&p) && (int16_t)c->ActionDefense == 20,
          "C11 cannot restore defense twice");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0325_pending_stamina_damage(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->CurrentStamina = 1;
    c->MaximumStamina = 100;
    CHECK(!csb_v1_runtime_decrement_stamina_pc34(&p, 1, 8) &&
          !csb_v1_runtime_decrement_stamina_pc34(&p, 0, 0),
          "F0325 rejects invalid champion and cost");
    CHECK(csb_v1_runtime_decrement_stamina_pc34(&p, 0, 8) &&
          c->CurrentStamina == 0 && c->CurrentHealth == 100 &&
          p.champion_pending_damage[0] == 3,
          "F0325 queues half the stamina underflow without immediate HP loss");
    CHECK(csb_v1_runtime_tick_v1(&p) && c->CurrentHealth == 97 &&
          p.champion_pending_damage[0] == 0,
          "F0320 applies queued stamina damage on the next tick");
    CHECK(csb_v1_runtime_decrement_stamina_pc34(&p, 0, 1) &&
          p.champion_pending_damage[0] == 0 &&
          csb_v1_runtime_tick_v1(&p) && c->CurrentHealth == 97,
          "F0325 rounds odd underflow down and F0320 does not apply damage twice");
    c->CurrentHealth = 2;
    CHECK(csb_v1_runtime_decrement_stamina_pc34(&p, 0, 6) &&
          c->CurrentHealth == 2 && p.champion_pending_damage[0] == 3 &&
          csb_v1_runtime_tick_v1(&p) && c->CurrentHealth == 0,
          "F0320 handles lethal queued stamina damage");
    /* F0325 still spends stamina; its nested F0321 rejects these targets. */
    c->CurrentHealth = 100;
    c->CurrentStamina = 1;
    p.candidate_champion_ordinal = 1;
    CHECK(csb_v1_runtime_decrement_stamina_pc34(&p, 0, 8) &&
          c->CurrentStamina == 0 && p.champion_pending_damage[0] == 0,
          "F0325 does not queue F0321 damage for the candidate");
    p.candidate_champion_ordinal = 0;
    p.victory = 1;
    c->CurrentStamina = 1;
    CHECK(csb_v1_runtime_decrement_stamina_pc34(&p, 0, 8) &&
          c->CurrentStamina == 0 && p.champion_pending_damage[0] == 0,
          "F0325 does not queue F0321 damage after game won");
    p.victory = 0;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0328_throw_stamina_underflow(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128] = { 0 };
    CSB_V1_Champion *c;
    int projectile;
    memset(&dungeon, 0, sizeof(dungeon));
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 100;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    /* F0140 junk subtype 25 weighs 81; F0305 costs 40 stamina. */
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, 25);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->CurrentStamina = 5;
    c->MaximumStamina = 100;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = (uint16_t)(THING_TYPE_JUNK << 10);
    CHECK(csb_v1_runtime_get_object_weight_pc34_compat(&p,
              c->Slots[CSB_V1_SLOT_ACTION_HAND]) == 81 &&
          csb_v1_runtime_throw_action_hand(&p, 0, &projectile) == 1 &&
          c->CurrentStamina == 0 && p.champion_pending_damage[0] == 17 &&
          c->CurrentHealth == 100,
          "F0328 spends F0305 weight stamina and queues F0325 overflow");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 && c->CurrentHealth == 83,
          "F0320 applies throw stamina overflow on the next tick");
    p.dungeon_handle = NULL; /* The fixture owns the stack-allocated dungeon. */
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0390_runtime_acting_order(void)
{
    CSB_V1_RuntimeProfile p;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    CHECK(csb_v1_runtime_set_acting_champion_ordinal(&p, 1) == 0 &&
          csb_v1_runtime_set_acting_champion_ordinal(&p, 2) == -1,
          "G0506 accepts only an existing champion ordinal");
    p.csbwin_party_sleeping = 1;
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 && p.acting_champion_ordinal == 0 &&
          (p.party_state.Champions[0].Attributes & 0x8000u) &&
          csb_v1_runtime_take_f0388_clear_acting(&p) == 1 &&
          csb_v1_runtime_take_f0388_clear_acting(&p) == 0,
          "F0390 invokes F0388 while resting and publishes one UI clear receipt");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0322_native_poison_words(void)
{
    const CSB_V1_VariantId variants[2] = {
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_ST21_EN
    };
    int i;
    for (i = 0; i < 2; ++i) {
        CSB_V1_RuntimeProfile p;
        struct DM1_Event_V1 event;
        int next;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[i];
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.party_state.Champions[0].CurrentHealth = 100;
        p.party_state.Champions[0].MaximumHealth = 100;
        p.party_state.Champions[0].PoisonEventCount = 1;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_POISON_CHAMPION;
        event.map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
        /* F0322 uses EVENT.B.Attack. Deliberately poison C with unrelated
         * bytes to ensure a native save's unused C field is ignored. */
        event.b_mapX = i == 0 ? 3 : 1;
        event.b_mapY = i == 0 ? 1 : 3;
        event.c_cell = 0x55;
        event.c_effect = 0x66;
        CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&p) == 1 &&
              p.party_state.Champions[0].CurrentHealth == 96 &&
              p.party_state.Champions[0].PoisonEventCount == 1,
              "C75 reads full native 0x0103 attack before F0320");
        next = find_queued_event_type(&p, DM1_EVENT_POISON_CHAMPION);
        CHECK(next >= 0 && p.timeline_queue.events[next].b_mapX == (i == 0 ? 2 : 1) &&
              p.timeline_queue.events[next].b_mapY == (i == 0 ? 1 : 2),
              "C75 writes native 0x0102 continuation for saving");
        if (next >= 0) {
            p.timeline_queue.events[next].map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
            (void)dm1v1_event_fix_existing_placement(&p.timeline_queue, next);
            CHECK(csb_v1_runtime_set_candidate_champion_ordinal(&p, 1) == 0 &&
                  csb_v1_runtime_tick_v1(&p) == 1 &&
                  p.party_state.Champions[0].CurrentHealth == 96 &&
                  p.party_state.Champions[0].PoisonEventCount == 0 &&
                  find_queued_event_type(&p, DM1_EVENT_POISON_CHAMPION) < 0,
                  "C75 consumes its count but F0322 ignores a mirror candidate");
        }
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0304_statistic_byte_wrap(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    csb_v1_runtime_init(&p, NULL);
    p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = 0x12345678u;
    p.game_time = 200;
    c = &p.party_state.Champions[0];
    c->SkillExperienceValid = 1;
    c->SkillExperience[0] = 499;
    c->MaximumHealth = c->MaximumStamina = 100;
    c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] = 255;
    c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] = 50;
    CHECK(csb_v1_runtime_add_skill_experience_pc34(&p, 0, 0, 1) == 1 &&
              c->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_MAX] == 1 &&
              c->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_MAX] == 51,
          "F0304 wraps native statistic bytes when level-up increments exceed 255");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0331_temporary_experience_cadence(void)
{
    CSB_V1_RuntimeProfile profile;
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 3;
    profile.party_state.Champions[0].CurrentHealth = 10;
    profile.party_state.Champions[1].CurrentHealth = 0;
    profile.party_state.Champions[2].CurrentHealth = 10;
    profile.party_state.Champions[0].SkillTemporaryExperience[0] = 2;
    profile.party_state.Champions[0].SkillTemporaryExperience[19] = 1;
    profile.party_state.Champions[0].SkillTemporaryExperience[1] = -1;
    profile.party_state.Champions[1].SkillTemporaryExperience[0] = 2;
    profile.party_state.Champions[2].SkillTemporaryExperience[0] = 2;
    CHECK(csb_v1_runtime_set_candidate_champion_ordinal(&profile, 3) == 0 &&
          csb_v1_runtime_set_candidate_champion_ordinal(&profile, 4) == -1 &&
          profile.candidate_champion_ordinal == 3,
          "G0299 candidate ordinal is 1-based and rejects invalid values");
    profile.game_time = 62u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[0] == 2,
          "F0331 does not decay temporary XP before the 64-tick boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[0] == 1 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[19] == 0 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[1] == -1 &&
          profile.party_state.Champions[1].SkillTemporaryExperience[0] == 2 &&
          profile.party_state.Champions[2].SkillTemporaryExperience[0] == 2,
          "F0331 decays positive XP only for living non-candidates across all skills");
    CHECK(csb_v1_runtime_set_candidate_champion_ordinal(&profile, 0) == 0,
          "G0299 clears after candidate confirmation");
    profile.csbwin_party_sleeping = 1;
    profile.game_time = 79u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[0] == 0 &&
          profile.party_state.Champions[0].SkillTemporaryExperience[19] == 0 &&
          profile.party_state.Champions[2].SkillTemporaryExperience[0] == 1,
          "resting F0331 uses 16-tick cadence and never underflows zero");
    csb_v1_runtime_cleanup(&profile);
}

static void test_csb_skill_temp_native_word_signedness(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_JA,
        CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_ST_F20E
    };
    unsigned int i;
    for (i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        int is_unsigned = i < 2;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[i];
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->CurrentStamina = c->MaximumStamina = 100;
        c->SkillExperienceValid = 1;
        c->SkillTemporaryExperience[0] = (int16_t)0x8000u;
        CHECK(csb_v1_runtime_get_champion_skill_level(&p, 0, 0) ==
                  (is_unsigned ? 8 : 1),
              "F0303 interprets the temporary XP word in native signedness");
        p.game_time = 63u;
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
                  (uint16_t)c->SkillTemporaryExperience[0] ==
                      (is_unsigned ? 0x7fffu : 0x8000u),
              "F0331 decays unsigned high-bit XP while preserving signed ST values");
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_party_scents_decay_on_source_tick_boundaries(void)
{
    CSB_V1_RuntimeProfile profile;

    printf("\n-- CSB F0331 party scent decay cadence --\n");
    csb_v1_runtime_init(&profile, NULL);
    profile.pc34_party_scents.count = 2u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){ 1u, 2u, 0u, 24u };
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){ 2u, 2u, 0u, 24u };
    profile.champion_count = 1;
    profile.game_time = 63u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "F0331 active-party fixture advances to the 64-tick boundary");
    CHECK(profile.pc34_party_scents.entries[0].strength == 23u &&
              profile.pc34_party_scents.entries[1].strength == 24u,
          "F0331 decays older scents but preserves the newest trail entry");

    csb_v1_runtime_init(&profile, NULL);
    profile.pc34_party_scents.count = 2u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){ 1u, 2u, 0u, 24u };
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){ 2u, 2u, 0u, 24u };
    profile.champion_count = 1;
    profile.csbwin_party_sleeping = 1;
    profile.game_time = 15u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "F0331 sleeping-party fixture advances to the 16-tick boundary");
    CHECK(profile.pc34_party_scents.entries[0].strength == 23u &&
              profile.pc34_party_scents.entries[1].strength == 24u,
          "F0331 uses its faster scent decay cadence while the party sleeps");

    csb_v1_runtime_init(&profile, NULL);
    profile.champion_count = 1;
    profile.game_time = 63u;
    profile.party_x = 3;
    profile.party_y = 4;
    profile.current_level = 2;
    profile.pc34_party_scents.count = 5u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){ 3u, 4u, 2u, 1u };
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){ 3u, 4u, 1u, 1u };
    profile.pc34_party_scents.entries[2] =
        (DM1_V1_NeedsScentPc34Compat){ 3u, 4u, 2u, 7u };
    profile.pc34_party_scents.entries[3] =
        (DM1_V1_NeedsScentPc34Compat){ 4u, 4u, 2u, 1u };
    profile.pc34_party_scents.entries[4] =
        (DM1_V1_NeedsScentPc34Compat){ 5u, 4u, 2u, 8u };
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.pc34_party_scents.count == 5u &&
          profile.pc34_party_scents.entries[0].strength == 1u &&
          profile.pc34_party_scents.entries[1].strength == 0u &&
          profile.pc34_party_scents.entries[2].strength == 7u &&
          profile.pc34_party_scents.entries[3].strength == 0u &&
          profile.pc34_party_scents.entries[4].strength == 8u,
          "F0331 preserves all current-location scents but decays other maps");

    profile.game_time = 127u;
    profile.pc34_party_scents.entries[0].mapX = 0u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.pc34_party_scents.count == 3u &&
          profile.pc34_party_scents.entries[0].mapIndex == 2u &&
          profile.pc34_party_scents.entries[0].strength == 7u &&
          profile.pc34_party_scents.entries[1].strength == 0u &&
          profile.pc34_party_scents.entries[2].strength == 8u,
          "F0331 removes expired leading scents and rechecks shifted entries");
}

/* MENU.C F0412 Torch uses native paid symbols and F0304, then F0330.
 * Exercise both source byte orders and the F0257 decay without sleeping
 * through the full light duration. */
static void test_csb_f0412_torch(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_TorchCastReceiptPc34 receipt;
        int event_index, light_index = -1;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 0;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1;
        c->SkillExperience[16] = 4000; /* F0303 level four */
        c->EnableActionEventIndex = -1;
        c->ActionIndex = CSB_V1_ACTION_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
        c->SymbolStep = 2;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->CurrentMana = 17; /* F0399 has already charged the runes */
        CHECK(csb_v1_runtime_cast_torch_pc34(&p, 0, 0x00690000u, 1, 16, 0x3c53, &receipt) &&
              receipt.result == 1 && receipt.experience == 36 &&
              receipt.light_power == 3 && receipt.light_ticks == 2640 &&
              receipt.disabled_ticks == 15 && c->CurrentMana == 17 &&
              c->Incantation[0] == 0 && c->SymbolStep == 0 &&
              c->SkillExperience[16] == 4036 && c->SkillExperience[3] == 36 &&
              p.party_state.MagicalLightAmount == 24,
              "F0412 Torch uses paid runes, native XP and G0039 light");
        event_index = c->EnableActionEventIndex;
        CHECK(event_index >= 0 &&
              p.timeline_queue.events[event_index].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 15u &&
              (c->Attributes & 8u), "F0412 Torch schedules C11 at fifteen ticks");
        for (int i = 0; i < p.timeline_queue.maxEvents; ++i)
            if (p.timeline_queue.events[i].type == DM1_EVENT_LIGHT) light_index = i;
        CHECK(light_index >= 0 &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[light_index].map_time) == 2640u,
              "F0404 schedules C70 at source light duration");
        for (int i = 0; i < 16; ++i) csb_v1_runtime_tick_v1(&p);
        CHECK(c->EnableActionEventIndex == -1 && !(c->Attributes & 8u) &&
              p.party_state.MagicalLightAmount == 24, "F0253 releases Torch action before light expires");
        p.game_time = 2640;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.MagicalLightAmount == 12,
              "F0257 removes the first Torch light difference");
        p.game_time = 2644;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.MagicalLightAmount == 5,
              "F0257 removes the second Torch light difference");
        p.game_time = 2648;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.MagicalLightAmount == 0,
              "F0257 removes the final Torch light difference");
        csb_v1_runtime_cleanup(&p);
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_TorchCastReceiptPc34 receipt;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 0;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->ActionIndex = CSB_V1_ACTION_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
        c->SymbolStep = 2;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        CHECK(csb_v1_runtime_cast_torch_pc34(&p, 0, 0x00690000u, 1, 16, 0x3c53, &receipt) &&
              receipt.result == 2 && receipt.experience == 18 &&
              c->SkillExperience[16] == 18 && c->Incantation[0] == 0 &&
              c->SymbolStep == 0 && c->EnableActionEventIndex == -1 &&
              p.party_state.MagicalLightAmount == 0 && p.timeline_queue.eventCount == 0,
              "F0412 practice failure awards reduced XP and clears symbols without C70/C11");
        csb_v1_runtime_cleanup(&p);
    }
}

/* MENU.C F0412 / CHAMPION.C F0327/F0326. Verify source power,
 * step energy, C48/C11, paid mana, facing and practice failure. */
static void test_csb_f0412_fireball(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int mana_max = 0; mana_max <= 64; mana_max += 64) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_Champion *c;
            CSB_V1_FireballCastReceiptPc34 receipt;
            int slot, event;
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v];
            p.party_state_valid = p.csbwin_random_seed_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 1;
            p.party_dir = 1;
            p.game_time = 100;
            p.csbwin_last_monster_attack_time = 0;
            c = &p.party_state.Champions[0];
            c->CurrentHealth = c->MaximumHealth = 100;
            c->CurrentMana = 17;
            c->MaximumMana = (int16_t)mana_max;
            c->SkillExperienceValid = 1;
            c->SkillExperience[16] = 4000; /* F0303 level four */
            c->EnableActionEventIndex = -1;
            c->ActionIndex = CSB_V1_ACTION_NONE;
            c->Direction = 2; c->Cell = 3;
            c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
            c->Incantation[2] = 0x6f; c->SymbolStep = 3;
            for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j) c->Slots[j] = THING_NONE;
            int cast_ok = csb_v1_runtime_cast_fireball_pc34(&p, 0, 0x00696f00u, 3, 16, 0xa802, &receipt);

            CHECK(cast_ok &&
                  receipt.result == 1 && receipt.experience == 80 &&
                  receipt.kinetic_energy == (mana_max ? 36 : 39) &&
                  receipt.step_energy == (mana_max ? 2 : 9) &&
                  receipt.disabled_ticks == 42 &&
                  receipt.movement_disabled_ticks == ((v == 0 || v == 2 || v == 3) ? 0 : 4) &&
                  ((v == 0 || v == 2 || v == 3) || receipt.movement_direction == 1) &&
                  c->Direction == 1 &&
                  c->CurrentMana == 17 && !c->Incantation[0] && !c->SymbolStep &&
                  c->SkillExperience[16] == 4080 && c->SkillExperience[3] == 80 &&
                  c->ActionIndex == CSB_V1_ACTION_NONE &&
                  (c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS),
                  "F0412 Fireball commits native XP, direction, statistics and source energy");
            slot = receipt.projectile_slot;
            CHECK(slot >= 0 && slot < PROJECTILE_LIST_CAPACITY &&
                  p.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL &&
                  p.projectiles.entries[slot].kineticEnergy == (mana_max ? 36 : 39) &&
                  p.projectiles.entries[slot].stepEnergy == (mana_max ? 2 : 9) &&
                  p.projectiles.entries[slot].attack == 90 &&
                  p.projectiles.entries[slot].direction == 1 &&
                  p.projectiles.entries[slot].cell == 2 &&
                  p.projectiles.entries[slot].firstMoveGraceFlag,
                  "F0326 creates the source C14 at the champion cell");
            event = c->EnableActionEventIndex;
            CHECK(event >= 0 && p.timeline_queue.events[event].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                  DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) == 142u,
                  "F0330 schedules Fireball C11 at +42");
            {
                int found = 0;
                for (int j = 0; j < p.timeline_queue.maxEvents; ++j)
                    if (p.timeline_queue.events[j].type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
                        DM1_MAP_TIME_TIME(p.timeline_queue.events[j].map_time) == 101u) found++;
                CHECK(found == 1, "F0212 schedules the first C48 at +1");
            }
            csb_v1_runtime_cleanup(&p);
        }
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_FireballCastReceiptPc34 receipt;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.party_dir = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->CurrentMana = -1;
        c->SkillExperienceValid = 1; c->SkillExperience[16] = 4000;
        c->EnableActionEventIndex = -1; c->Direction = 2;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
        c->Incantation[2] = 0x6f; c->SymbolStep = 3;
        for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j) c->Slots[j] = THING_NONE;
        CHECK(csb_v1_runtime_cast_fireball_pc34(&p, 0, 0x00696f00u, 3, 16, 0xa802, &receipt) &&
              receipt.result == 1 && receipt.projectile_slot == -1 &&
              !receipt.movement_disabled_ticks && !p.projectiles.count &&
              c->CurrentMana == -1 && c->Direction == 1 &&
              !(c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATISTICS) &&
              c->SkillExperience[16] > 4000 && c->EnableActionEventIndex >= 0 &&
              !c->Incantation[0] && !c->SymbolStep,
              "F0327 mana rejection still completes F0412 XP/C11 and clears symbols");
        csb_v1_runtime_cleanup(&p);
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_FireballCastReceiptPc34 receipt;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
        c->Incantation[2] = 0x6f; c->SymbolStep = 3;
        CHECK(csb_v1_runtime_cast_fireball_pc34(&p, 0, 0x00696f00u, 3, 16, 0xa802, &receipt) &&
              receipt.result == 2 && receipt.projectile_slot == -1 &&
              !c->Incantation[0] && !c->SymbolStep && c->EnableActionEventIndex == -1 &&
              !p.projectiles.count && !p.timeline_queue.eventCount,
              "F0412 Fireball practice failure has no C14 or C11");
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0412_lightning(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int mana_max = 0; mana_max <= 64; mana_max += 64) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_Champion *c;
            CSB_V1_FireballCastReceiptPc34 receipt;
            int slot, event;
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v];
            p.party_state_valid = p.csbwin_random_seed_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 1;
            p.party_dir = 1;
            p.game_time = 100;
            p.csbwin_last_monster_attack_time = 0;
            p.csbwin_random_seed = 3; /* XP roll 2, practice roll 15 */
            c = &p.party_state.Champions[0];
            c->CurrentHealth = c->MaximumHealth = 100;
            c->CurrentMana = 17;
            c->MaximumMana = (int16_t)mana_max;
            c->SkillExperienceValid = 1;
            c->SkillExperience[17] = 4000; /* F0303 level four */
            c->EnableActionEventIndex = -1;
            c->ActionIndex = CSB_V1_ACTION_NONE;
            c->Direction = 2; c->Cell = 3;
            c->Incantation[0] = 0x60; c->Incantation[1] = 0x68;
            c->Incantation[2] = 0x6e; c->Incantation[3] = 0x76; c->SymbolStep = 4;
            for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j) c->Slots[j] = THING_NONE;
            int cast_ok = csb_v1_runtime_cast_lightning_pc34(&p, 0, 0x00686e76u, 4, 17, 0x7822, &receipt);

            CHECK(cast_ok &&
                  receipt.result == 1 && receipt.experience == 107 &&
                  receipt.kinetic_energy == (mana_max ? 36 : 39) &&
                  receipt.step_energy == (mana_max ? 2 : 9) &&
                  receipt.disabled_ticks == 30 && receipt.movement_disabled_ticks == (v ? 4 : 0) &&
                  (!v || receipt.movement_direction == 1) && c->Direction == 1 &&
                  c->CurrentMana == 17 && !c->Incantation[0] && !c->SymbolStep &&
                  c->SkillExperience[17] == 4107 && c->SkillExperience[3] == 107 &&
                  c->ActionIndex == CSB_V1_ACTION_NONE,
                  "F0412 Lightning commits native XP, direction and source energy");
            slot = receipt.projectile_slot;
            CHECK(slot >= 0 && slot < PROJECTILE_LIST_CAPACITY &&
                  p.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_LIGHTNING_BOLT &&
                  p.projectiles.entries[slot].kineticEnergy == (mana_max ? 36 : 39) &&
                  p.projectiles.entries[slot].stepEnergy == (mana_max ? 2 : 9) &&
                  p.projectiles.entries[slot].attack == 90 &&
                  p.projectiles.entries[slot].attackTypeCode == COMBAT_ATTACK_LIGHTNING &&
                  p.projectiles.entries[slot].direction == 1 &&
                  p.projectiles.entries[slot].cell == 2 &&
                  p.projectiles.entries[slot].firstMoveGraceFlag,
                  "F0326 creates the source C14 at the champion cell");
            event = c->EnableActionEventIndex;
            CHECK(event >= 0 && p.timeline_queue.events[event].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                  DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) == 130u,
                  "F0330 schedules Lightning C11 at +30");
            {
                int found = 0;
                for (int j = 0; j < p.timeline_queue.maxEvents; ++j)
                    if (p.timeline_queue.events[j].type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS &&
                        DM1_MAP_TIME_TIME(p.timeline_queue.events[j].map_time) == 101u) found++;
                CHECK(found == 1, "F0212 schedules the first C48 at +1");
            }
            csb_v1_runtime_cleanup(&p);
        }
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_FireballCastReceiptPc34 receipt;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x68;
        c->Incantation[2] = 0x6e; c->Incantation[3] = 0x76; c->SymbolStep = 4;
        CHECK(csb_v1_runtime_cast_lightning_pc34(&p, 0, 0x00686e76u, 4, 17, 0x7822, &receipt) &&
              receipt.result == 2 && receipt.projectile_slot == -1 &&
              !c->Incantation[0] && !c->SymbolStep && c->EnableActionEventIndex == -1 &&
              !p.projectiles.count && !p.timeline_queue.eventCount,
              "F0412 Lightning practice failure has no C14 or C11");
        csb_v1_runtime_cleanup(&p);
    }
}

/* MENU.C F0412: Des Ew uses Earth skill and C003, which F0217
 * permits against non-material creatures. Verify the native C14 and C11. */
static void test_csb_f0412_open_door(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
                                   CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_FireballCastReceiptPc34 receipt;
        CSB_V1_Champion *c;
        int slot, event;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.party_dir = 1; p.game_time = 100; p.csbwin_random_seed = 3;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->CurrentMana = 17; c->MaximumMana = 64;
        c->SkillExperienceValid = 1; c->SkillExperience[17] = 4000;
        c->EnableActionEventIndex = -1; c->ActionIndex = CSB_V1_ACTION_NONE;
        c->Direction = 2; c->Cell = 3;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6b; c->SymbolStep = 2;
        CHECK(csb_v1_runtime_cast_open_door_pc34(&p, 0, 0x006b0000u, 1, 17, 0x3c42, &receipt) &&
              receipt.result == 1 && receipt.kinetic_energy == 60 &&
              receipt.disabled_ticks == 15 && c->CurrentMana == 17 &&
              c->Direction == 1 && !c->Incantation[0] && !c->SymbolStep &&
              c->SkillExperience[17] == 4076,
              "F0412 Zo doubles skill for energy only, preserving XP and facing");
        slot = receipt.projectile_slot;
        CHECK(slot >= 0 && slot < PROJECTILE_LIST_CAPACITY &&
              p.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_OPEN_DOOR &&
              p.projectiles.entries[slot].attackTypeCode == COMBAT_ATTACK_MAGIC &&
              p.projectiles.entries[slot].kineticEnergy == 60 &&
              p.projectiles.entries[slot].attack == 90 &&
              p.projectiles.entries[slot].reserved1 == 0xff84 &&
              p.projectiles.entries[slot].firstMoveGraceFlag,
              "F0412 Zo creates native C004 projectile");
        event = c->EnableActionEventIndex;
        CHECK(event >= 0 && p.timeline_queue.events[event].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) == 115u,
              "F0412 Zo schedules C11 at +15");
        csb_v1_runtime_cleanup(&p);
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_FireballCastReceiptPc34 receipt;
        CSB_V1_Champion *c;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6b; c->SymbolStep = 2;
        int ok = csb_v1_runtime_cast_open_door_pc34(&p, 0, 0x006b0000u, 1, 17, 0x3c42, &receipt);
        fprintf(stderr, "ZO ok=%d result=%d energy=%d ticks=%d mana=%d dir=%d inc=%d step=%d xp=%u exp=%d\n", ok, receipt.result, receipt.kinetic_energy, receipt.disabled_ticks, c->CurrentMana, c->Direction, c->Incantation[0], c->SymbolStep, c->SkillExperience[17], receipt.experience);
        CHECK(ok &&
              receipt.result == 2 && receipt.projectile_slot == -1 &&
              !c->Incantation[0] && !c->SymbolStep && c->EnableActionEventIndex == -1 &&
              !p.projectiles.count && !p.timeline_queue.eventCount,
              "F0412 Zo practice failure creates no C14 or C11");
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0412_weaken(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
                                   CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_FireballCastReceiptPc34 receipt;
        CSB_V1_Champion *c;
        int slot, event;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.party_dir = 1; p.game_time = 100; p.csbwin_random_seed = 3;
        p.csbwin_last_monster_attack_time = 0;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->CurrentMana = 17; c->MaximumMana = 64;
        c->SkillExperienceValid = 1; c->SkillExperience[18] = 4000;
        c->EnableActionEventIndex = -1; c->ActionIndex = CSB_V1_ACTION_NONE;
        c->Direction = 2; c->Cell = 3;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6a;
        c->Incantation[2] = 0x6d; c->SymbolStep = 3;
        CHECK(csb_v1_runtime_cast_weaken_pc34(&p, 0, 0x006a6d00u, 1, 18, 0x5032, &receipt) &&
              receipt.result == 1 && receipt.experience == 38 &&
              receipt.kinetic_energy == 36 && receipt.step_energy == 2 &&
              receipt.disabled_ticks == 20 && receipt.movement_disabled_ticks == (v ? 4 : 0) &&
              c->CurrentMana == 17 && c->Direction == 1 &&
              !c->Incantation[0] && !c->SymbolStep && c->SkillExperience[18] == 4038,
              "F0412 Weaken commits native Earth XP, facing and source energy");
        slot = receipt.projectile_slot;
        CHECK(slot >= 0 && slot < PROJECTILE_LIST_CAPACITY &&
              p.projectiles.entries[slot].projectileSubtype == PROJECTILE_SUBTYPE_HARM_NON_MATERIAL &&
              p.projectiles.entries[slot].attackTypeCode == COMBAT_ATTACK_MAGIC &&
              p.projectiles.entries[slot].kineticEnergy == 36 &&
              p.projectiles.entries[slot].attack == 90 &&
              p.projectiles.entries[slot].reserved1 == 0xff83 &&
              p.projectiles.entries[slot].firstMoveGraceFlag,
              "F0326 Weaken creates source C003 C14");
        event = c->EnableActionEventIndex;
        CHECK(event >= 0 && p.timeline_queue.events[event].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) == 120u,
              "F0330 schedules Weaken C11 at +20");
        csb_v1_runtime_cleanup(&p);
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_FireballCastReceiptPc34 receipt;
        CSB_V1_Champion *c;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6a;
        c->Incantation[2] = 0x6d; c->SymbolStep = 3;
        CHECK(csb_v1_runtime_cast_weaken_pc34(&p, 0, 0x006a6d00u, 1, 18, 0x5032, &receipt) &&
              receipt.result == 2 && receipt.projectile_slot == -1 &&
              !c->Incantation[0] && !c->SymbolStep && c->EnableActionEventIndex == -1 &&
              !p.projectiles.count && !p.timeline_queue.eventCount,
              "F0412 Weaken practice failure creates no C14 or C11");
        csb_v1_runtime_cleanup(&p);
    }
}

/* G0487 F0412: Des Ven / Oh Ven are Water spells. F0327 launches
 * FF86 / FF87 with attack 90; F0216 distinguishes poison bolt from cloud. */
static void test_csb_f0412_poison(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_MULTI, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int cloud = 0; cloud < 2; ++cloud) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_Champion *c;
            CSB_V1_FireballCastReceiptPc34 receipt;
            DM1ProjectileImpactReceipt_Compat impact;
            struct RngState_Compat rng = {0};
            int slot, event;
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v];
            p.party_state_valid = p.csbwin_random_seed_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 1;
            p.party_dir = 1; p.game_time = 100; p.csbwin_random_seed = 3;
            p.csbwin_last_monster_attack_time = 0;
            c = &p.party_state.Champions[0];
            c->CurrentHealth = c->MaximumHealth = 100;
            c->CurrentMana = 17; c->MaximumMana = 64;
            c->SkillExperienceValid = 1; c->SkillExperience[19] = 4000;
            c->EnableActionEventIndex = -1; c->ActionIndex = CSB_V1_ACTION_NONE;
            c->Direction = 2; c->Cell = 3;
            c->Incantation[0] = 0x60; c->Incantation[1] = cloud ? 0x68 : 0x6a;
            c->Incantation[2] = 0x6c; c->SymbolStep = 3;
            CHECK(csb_v1_runtime_cast_poison_pc34(&p, 0,
                  cloud ? 0x00686c00u : 0x006a6c00u, cloud ? 3 : 1,
                  19, cloud ? 0x6c72 : 0x4062, &receipt) &&
                  receipt.result == 1 && receipt.experience == (cloud ? 82 : 38) &&
                  receipt.kinetic_energy == 36 && receipt.step_energy == 2 &&
                  receipt.disabled_ticks == (cloud ? 27 : 16) &&
                  c->CurrentMana == 17 && c->Direction == 1 &&
                  c->SkillExperience[19] == (cloud ? 4082 : 4038) &&
                  !c->Incantation[0] && !c->SymbolStep,
                  "F0412 poison commits Water XP, facing, and paid runes");
            slot = receipt.projectile_slot;
            CHECK(slot >= 0 && slot < PROJECTILE_LIST_CAPACITY &&
                  p.projectiles.entries[slot].projectileSubtype ==
                      (cloud ? PROJECTILE_SUBTYPE_POISON_CLOUD : PROJECTILE_SUBTYPE_POISON_BOLT) &&
                  p.projectiles.entries[slot].reserved1 == (cloud ? 0xff87 : 0xff86) &&
                  p.projectiles.entries[slot].attackTypeCode == COMBAT_ATTACK_MAGIC &&
                  p.projectiles.entries[slot].attack == 90 &&
                  p.projectiles.entries[slot].kineticEnergy == 36 &&
                  p.projectiles.entries[slot].firstMoveGraceFlag,
                  "F0326 creates the source poison C14");
            if (slot >= 0 && slot < PROJECTILE_LIST_CAPACITY) {
                memset(&impact, 0, sizeof(impact));
                CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
                      &p.projectiles.entries[slot], p.variant_id, 1,
                      PROJECTILE_RESULT_HIT_CREATURE, &rng, &impact) &&
                      impact.attackTypeCode == COMBAT_ATTACK_MAGIC &&
                      impact.impactAttack == (cloud ? 0 :
                          variants[v] == CSB_V1_VARIANT_ST20_EN ? 1 : 3) &&
                      impact.poisonAttack == (cloud ? 0 : 36),
                      "F0216 preserves platform poison and cloud impact behavior");
            }
            event = c->EnableActionEventIndex;
            CHECK(event >= 0 && p.timeline_queue.events[event].type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                  DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) ==
                      (unsigned)(100 + (cloud ? 27 : 16)),
                  "F0330 schedules the poison C11 at the source delay");
            csb_v1_runtime_cleanup(&p);
        }
    }
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_FireballCastReceiptPc34 receipt;
        CSB_V1_Champion *c;
        csb_v1_runtime_init(&p, NULL);
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6a;
        c->Incantation[2] = 0x6c; c->SymbolStep = 3;
        CHECK(!csb_v1_runtime_cast_poison_pc34(&p, 0, 0x00686c00u,
              3, 19, 0x6c72, &receipt) && c->Incantation[1] == 0x6a &&
              !p.projectiles.count && !p.timeline_queue.eventCount,
              "F0412 rejects mismatched poison runes without mutation");
        CHECK(csb_v1_runtime_cast_poison_pc34(&p, 0, 0x006a6c00u,
              1, 19, 0x4062, &receipt) && receipt.result == 2 &&
              receipt.projectile_slot == -1 && !c->Incantation[0] &&
              c->EnableActionEventIndex == -1 && !p.projectiles.count &&
              !p.timeline_queue.eventCount,
              "F0412 poison practice failure creates no C14 or C11");
        csb_v1_runtime_cleanup(&p);
    }
}

/* F0225: F0213 HNM255 is published on an in-bounds square even
 * without Chaos. A boundary has no C15; Chaos requires native F0267/F0446. */
static void test_csb_f0225_no_chaos(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[128];
    int event;
    memset(&d, 0, sizeof(d)); memset(raw, 0, sizeof(raw));
    d.raw_data = raw; d.raw_size = sizeof(raw);
    d.level_count = 1; d.level_widths[0] = d.level_heights[0] = 3;
    d.square_bytes = 1; d.level_offsets[0] = 0;
    memset(raw, 0x20, 9); /* source corridor squares */
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d; p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.party_x = p.party_y = 1; p.party_dir = 1; p.game_time = 100;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_state.Champions[0].Direction = 0;
    CHECK(csb_v1_runtime_fuse_no_chaos_pc34(&p, 0) == 1 &&
          p.party_state.Champions[0].Direction == 1 && p.explosions.count == 1 &&
          p.explosions.entries[0].explosionType == C003_EXPLOSION_HARM_NON_MATERIAL &&
          p.explosions.entries[0].attack == 255 &&
          p.explosions.entries[0].mapX == 2 && p.explosions.entries[0].mapY == 1 &&
          p.explosions.entries[0].centered,
          "F0225 creates centered native HNM255 on the front square");
    event = 0;
    for (int j = 0; j < p.timeline_queue.maxEvents; ++j)
        if (p.timeline_queue.events[j].type == DM1_EVENT_EXPLOSION &&
            DM1_MAP_TIME_TIME(p.timeline_queue.events[j].map_time) == 101u) ++event;
    CHECK(event == 1, "F0213 schedules the native C25 at +1");
    p.party_x = 2;
    CHECK(csb_v1_runtime_fuse_no_chaos_pc34(&p, 0) == 1 && p.explosions.count == 1,
          "F0225 boundary completes without creating a C15");
    p.party_x = 1;
    raw[7] = 0x30; /* target square has a first-Thing list */
    d.square_first_thing_base = 80; d.square_first_thing_count = 1;
    raw[80] = 0; raw[81] = 0x10; /* C04 group 0 */
    d.thing_data_bases[4] = 90; d.thing_type_counts[4] = 1;
    raw[90] = 0xfe; raw[91] = 0xff; raw[94] = 23; /* Lord Chaos */
    CHECK(csb_v1_runtime_fuse_no_chaos_pc34(&p, 0) == -1 && p.explosions.count == 1,
          "F0225 refuses the unresolved native Chaos branch without publishing");
    raw[94] = 1;
    CHECK(csb_v1_runtime_fuse_no_chaos_pc34(&p, 0) == 1 && p.explosions.count == 2,
          "F0225 creates HNM for a non-Chaos group");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

/* A temporary runtime must not unload another runtime's current dungeon. */
static void test_csb_detached_runtime_cleanup(void)
{
    CSB_V1_RuntimeProfile probe;
    CSB_V1_DungeonData *dungeon = calloc(1, sizeof(*dungeon));
    if (!dungeon) { CHECK(0, "allocate dungeon owner fixture"); return; }
    dungeon->raw_data = malloc(8);
    if (!dungeon->raw_data) { free(dungeon); CHECK(0, "allocate dungeon bytes"); return; }
    dungeon->raw_size = 8; dungeon->raw_data[0] = 0x5a;
    csb_v1_dungeon_set_current(dungeon);
    csb_v1_runtime_init(&probe, NULL);
    csb_v1_runtime_cleanup(&probe);
    CHECK(csb_v1_dungeon_get_current() == dungeon && dungeon->raw_data &&
          dungeon->raw_data[0] == 0x5a,
          "detached runtime cleanup preserves the current dungeon owner");
    csb_v1_dungeon_unload();
    free(dungeon);
}

static void test_csb_f0412_vision(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
                                   CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int invisible = 0; invisible < 2; ++invisible) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_TorchCastReceiptPc34 receipt;
            int first = invisible ? (v ? 64 : 8) : 16;
            int second = invisible ? (v ? 96 : 12) : 36;
            int seen_first = 0, seen_second = 0;
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v];
            p.party_state_valid = p.csbwin_random_seed_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 2;
            for (int i = 0; i < 2; ++i) {
                CSB_V1_Champion *c = &p.party_state.Champions[i];
                c->CurrentHealth = c->MaximumHealth = 100;
                c->SkillExperienceValid = 1;
                c->SkillExperience[invisible ? 17 : 18] = 64000;
                c->EnableActionEventIndex = -1;
                c->Incantation[0] = (uint8_t)(0x60 + i);
                c->Incantation[1] = 0x68; c->Incantation[2] = 0x6d;
                c->Incantation[3] = invisible ? 0x77 : 0x76;
                c->SymbolStep = 4;
                CHECK(csb_v1_runtime_cast_vision_pc34(&p, i,
                          invisible ? 0x00686d77u : 0x00686d76u, 3,
                          invisible ? 17 : 18, invisible ? 0xb433 : 0x8423, &receipt) &&
                      receipt.result == 1 && receipt.disabled_ticks == (invisible ? 45 : 33) &&
                      !c->Incantation[0] && !c->SymbolStep,
                      "F0412 vision cast clears paid runes and schedules C11");
                if (invisible) {
                    for (int j = 0; j < 2; ++j) {
                        CSB_V1_Champion *member = &p.party_state.Champions[j];
                        CHECK(!!(member->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) ==
                                  (v != 0 && i == 0),
                              "F0412 first late invisibility marks all icons once");
                        member->Attributes &= ~CSB_V1_CHAMPION_ATTRIBUTE_ICON;
                    }
                }
            }
            CHECK((invisible ? p.csbwin_character_tail_invisible :
                               p.csbwin_character_tail_see_thru_walls) == 2,
                  "F0412 vision retains overlapping source counters");
            for (int i = 0; i < p.timeline_queue.maxEvents; ++i) {
                struct DM1_Event_V1 *e = &p.timeline_queue.events[i];
                if (e->type != (invisible ? DM1_EVENT_INVISIBILITY : DM1_EVENT_THIEVES_EYE))
                    continue;
                if (DM1_MAP_TIME_TIME(e->map_time) == (unsigned)first) ++seen_first;
                if (DM1_MAP_TIME_TIME(e->map_time) == (unsigned)second) ++seen_second;
            }
            CHECK(seen_first == 1 && seen_second == 1,
                  "F0412 vision schedules source-specific C71/C73 durations");
            p.game_time = (uint32_t)first;
            CHECK(csb_v1_runtime_tick_v1(&p) &&
                  (invisible ? p.csbwin_character_tail_invisible :
                               p.csbwin_character_tail_see_thru_walls) == 1,
                  "F0261 expires only the first vision contribution");
            p.game_time = (uint32_t)second;
            CHECK(csb_v1_runtime_tick_v1(&p) &&
                  (invisible ? p.csbwin_character_tail_invisible :
                               p.csbwin_character_tail_see_thru_walls) == 0,
                  "F0261 expires the last vision contribution");
            csb_v1_runtime_cleanup(&p);
        }
    }
}

/* MENU.C F0412:1926-1942 and TIMELINE.C F0257. Test both native
 * word orders, exact C70 timing/sign and the C11 disabled duration. */
static void test_csb_f0412_footprints(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    CSB_V1_TorchCastReceiptPc34 receipt;
    csb_v1_runtime_init(&p, NULL);
    p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.pc34_party_scents.count = 4;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->SkillExperienceValid = 1;
    c->SkillExperience[18] = 64000;
    c->EnableActionEventIndex = -1;
    c->ActionIndex = CSB_V1_ACTION_NONE;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    for (int ordinal = 1; ordinal <= 3; ordinal += 2) {
        c->Incantation[0] = (uint8_t)(0x5f + ordinal);
        c->Incantation[1] = 0x66; c->Incantation[2] = 0x70; c->Incantation[3] = 0x73;
        c->SymbolStep = 4;
        CHECK(csb_v1_runtime_cast_footprints_pc34(&p, 0, 0x00667073u,
                  1, 18, 0x4863, &receipt) && receipt.result == 1 &&
              receipt.light_ticks == (ordinal == 1 ? 64 : 256) &&
              p.pc34_party_scents.firstScentIndex == 4 &&
              p.pc34_party_scents.lastScentIndex == (ordinal == 1 ? 4 : 0),
              "F0412 Footprints selects the source scent window and duration");
    }
    CHECK(p.csbwin_character_tail_magic_footprints_active == 2,
          "overlapping Footprints retains two active effects");
    p.game_time = 64;
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          p.csbwin_character_tail_magic_footprints_active == 1,
          "first C79 expiry preserves the second Footprints effect");
    p.game_time = 256;
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          p.csbwin_character_tail_magic_footprints_active == 0,
          "second C79 expiry removes the final Footprints effect");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0412_light_and_darkness(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int darkness = 0; darkness < 2; ++darkness) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData dungeon;
            CSB_V1_Champion *c;
            CSB_V1_TorchCastReceiptPc34 receipt;
            int light_event = -1, word, expected_power = darkness ? -3 : 5;
            int skill = darkness ? 15 : 17;
            int duration = darkness ? 98 : 12048;
            int disabled = darkness ? 12 : 22;
            memset(&dungeon, 0, sizeof(dungeon));
            dungeon.level_count = 1;
            dungeon.map_difficulty[0] = 1;
            csb_v1_runtime_init(&p, NULL);
            p.dungeon_handle = &dungeon; /* borrowed */
            p.dungeon_view_palette_index = 2; /* 40 light */
            p.variant_id = variants[v];
            p.party_state_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 1;
            p.csbwin_random_seed_valid = 1;
            p.csbwin_random_seed = 0;
            p.party_state.MagicalLightAmount = 40;
            c = &p.party_state.Champions[0];
            c->CurrentHealth = c->MaximumHealth = 100;
            c->SkillExperienceValid = 1;
            c->SkillExperience[skill] = 64000; /* F0303 level eight */
            c->EnableActionEventIndex = -1;
            c->ActionIndex = CSB_V1_ACTION_NONE;
            for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
            c->Incantation[0] = 0x61;
            c->Incantation[1] = darkness ? 0x6a : 0x68;
            c->Incantation[2] = darkness ? 0x6f : 0x6f;
            c->Incantation[3] = darkness ? 0x77 : 0x76;
            c->SymbolStep = 4;
            c->CurrentMana = 17;
            CHECK(csb_v1_runtime_get_champion_skill_level(&p, 0, skill) == 8,
                  "F0412 light fixture has native skill level eight");
            CHECK(csb_v1_runtime_cast_light_pc34(&p, 0,
                      darkness ? 0x006a6f77u : 0x00686f76u,
                      darkness ? 1 : 4, skill, darkness ? 0x3013 : 0x5803, &receipt) &&
                  receipt.result == 1 && receipt.light_power == expected_power &&
                  receipt.light_ticks == duration && receipt.disabled_ticks == disabled &&
                  p.party_state.MagicalLightAmount == (darkness ? 16 : 80) &&
                  c->CurrentMana == 17 && !c->SymbolStep && !c->Incantation[0],
                  "F0412 Light/Darkness uses source skill scaling and paid runes");
            CHECK(p.dungeon_view_palette_index == (darkness ? 4 : 1),
                  "F0404 refreshes F0337 palette immediately after the cast");
            CHECK(c->EnableActionEventIndex >= 0 &&
                  DM1_MAP_TIME_TIME(p.timeline_queue.events[c->EnableActionEventIndex].map_time) ==
                      (unsigned)disabled, "F0412 Light/Darkness schedules source C11");
            for (int i = 0; i < p.timeline_queue.maxEvents; ++i)
                if (p.timeline_queue.events[i].type == DM1_EVENT_LIGHT) light_event = i;
            CHECK(light_event >= 0, "F0412 Light/Darkness schedules C70");
            if (light_event >= 0) {
                struct DM1_Event_V1 *event = &p.timeline_queue.events[light_event];
                word = v == 0 ? ((int)event->b_mapX << 8) | event->b_mapY
                              : event->b_mapX | ((int)event->b_mapY << 8);
                CHECK(word == ((-expected_power) & 0xffff) &&
                      DM1_MAP_TIME_TIME(event->map_time) == (unsigned)duration,
                      "F0412 C70 retains the inverse light delta and source duration");
                p.game_time = (uint32_t)duration;
                CHECK(csb_v1_runtime_tick_v1(&p) &&
                      p.party_state.MagicalLightAmount == (darkness ? 28 : 73),
                      "F0257 removes the first Light/Darkness increment");
                for (int step = 1; step < (darkness ? 3 : 5); ++step) {
                    p.game_time += 4;
                    CHECK(csb_v1_runtime_tick_v1(&p), "F0257 continues light decay");
                }
                CHECK(p.party_state.MagicalLightAmount == 40,
                      "F0257 restores pre-cast light after decay");
            }
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
    }
}

/* MENU.C F0412:1965-1980 / TIMELINE.C F0261:1975-1984.
 * Independent C74 records retain the applied amount, including the
 * >50 quarter-strength boundary, in the native word order. */
static void test_csb_f0412_party_shield(void)
{
    const DM1_Spell *spell = &dm1_spells[0]; /* ReDMCSB G0487: Ya Ir */
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_TorchCastReceiptPc34 receipt;
        int found = 0;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 0;
        p.party_state.ShieldDefense = 50;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1;
        c->SkillExperience[15] = 64000;
        c->EnableActionEventIndex = -1;
        c->ActionIndex = CSB_V1_ACTION_NONE;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x66;
        c->Incantation[2] = (uint8_t)(spell->symbols >> 8); c->SymbolStep = 3;
        CHECK(csb_v1_runtime_cast_party_shield_pc34(
                  &p, 0, (uint32_t)spell->symbols, spell->baseRequiredSkillLevel,
                  spell->skillIndex, spell->attributes, &receipt) &&
              receipt.result == 1 && receipt.disabled_ticks == 30 &&
              p.party_state.ShieldDefense == 58 && !c->SymbolStep,
              "F0412 applies full Party Shield at defense 50");
        for (int i = 0; i < p.timeline_queue.maxEvents; ++i) {
            struct DM1_Event_V1 *e = &p.timeline_queue.events[i];
            if (e->type == DM1_EVENT_PARTY_SHIELD) {
                int word = v == 0 ? (e->b_mapX << 8) | e->b_mapY
                                  : e->b_mapX | (e->b_mapY << 8);
                ++found;
                CHECK(word == 8 && DM1_MAP_TIME_TIME(e->map_time) == 64u,
                      "C74 stores actual defense and spell-power-squared duration");
            }
        }
        CHECK(found == 1, "F0412 schedules one C74");
        p.game_time = 30;
        CHECK(csb_v1_runtime_tick_v1(&p), "C11 releases first shield action");
        c->Incantation[0] = 0x61; c->Incantation[1] = 0x66;
        c->Incantation[2] = (uint8_t)(spell->symbols >> 8);
        c->Incantation[3] = 0; c->SymbolStep = 3;
        CHECK(csb_v1_runtime_cast_party_shield_pc34(
                  &p, 0, (uint32_t)spell->symbols, spell->baseRequiredSkillLevel,
                  spell->skillIndex, spell->attributes, &receipt) &&
              receipt.result == 1 && p.party_state.ShieldDefense == 61,
              "F0412 quarters the second shield above defense 50");
        p.game_time = 64;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.ShieldDefense == 53,
              "F0261 subtracts only the first C74 defense");
        p.game_time = 175;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.ShieldDefense == 50,
              "F0261 subtracts the second C74 defense independently");
        csb_v1_runtime_cleanup(&p);
    }
}

/* F0407 C038 owns native light and F0405 decrements the action-hand
 * charge after C70 admission. F0257 removes the light in two steps. */
static void test_csb_f0407_action_light(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    static const int types[] = {THING_TYPE_WEAPON, THING_TYPE_ARMOUR, THING_TYPE_JUNK};
    static const int shifts[] = {10, 9, 14};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (unsigned k = 0; k < sizeof(types) / sizeof(types[0]); ++k) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData d;
            uint16_t words[32] = {0};
            uint8_t *raw = (uint8_t *)(void *)words;
            unsigned mask = k == 2 ? 3u : 15u;
            memset(&d, 0, sizeof(d));
            d.raw_data = raw; d.raw_size = sizeof(words);
            d.thing_data_bases[types[k]] = 16;
            d.thing_type_counts[types[k]] = 1;
            test_put_le16(raw, 18, (uint16_t)((2u << shifts[k]) | 3u));
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v]; p.party_state_valid = 1; p.dungeon_handle = &d;
            p.party_state.ChampionCount = p.champion_count = 1;
            p.party_state.Champions[0].CurrentHealth = 100;
            p.party_state.Champions[0].Slots[CSB_V1_SLOT_ACTION_HAND] =
                (uint16_t)(types[k] << 10);
            p.party_state.MagicalLightAmount = 40;
            CHECK(csb_v1_runtime_action_light_f0407_pc34(&p, 0) &&
                  p.party_state.MagicalLightAmount == 52 &&
                  ((words[9] >> shifts[k]) & mask) == 1u,
                  "F0407 light adds twelve and decrements the native charge");
            p.game_time = 2500;
            CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.MagicalLightAmount == 45,
                  "F0257 removes the first light step at tick 2500");
            p.game_time = 2504;
            CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.MagicalLightAmount == 40,
                  "F0257 removes the final light step four ticks later");
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
    }
}

static void test_csb_f0407_media_action_base_xp(void)
{
    static const CSB_V1_VariantId zero[] = {
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA
    };
    static const int actions[] = {4, 36, 37, 41};
    static const int later[] = {1, 5, 1, 3};
    for (unsigned v = 0; v < sizeof(zero) / sizeof(zero[0]); ++v) {
        for (unsigned a = 0; a < sizeof(actions) / sizeof(actions[0]); ++a)
            CHECK(csb_v1_runtime_action_base_xp_pc34(zero[v], actions[a], later[a]) == 0,
                  "F0407 MEDIA359 special action has zero base experience");
        CHECK(csb_v1_runtime_action_base_xp_pc34(zero[v], 39, 30) == 30,
              "F0407 other action experience remains unchanged");
    }
    for (unsigned a = 0; a < sizeof(actions) / sizeof(actions[0]); ++a)
        CHECK(csb_v1_runtime_action_base_xp_pc34(
                  CSB_V1_VARIANT_AMIGA35_EN, actions[a], later[a]) == later[a] &&
              csb_v1_runtime_action_base_xp_pc34(
                  CSB_V1_VARIANT_AMIGA35_MULTI, actions[a], later[a]) == later[a],
              "F0407 MEDIA728 retains its source base experience");
}

/* MENU.C C039 uses G0496[39] = WATER and M002 (modulo).
 * Independent C73 timers must expire independently. */
static void test_csb_f0407_action_window(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        uint32_t seed;
        unsigned delay;
        int skill, found = 0;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v]; p.party_state_valid = 1;
        p.party_state.ChampionCount = p.champion_count = 1;
        p.csbwin_random_seed_valid = 1; p.csbwin_random_seed = 12345;
        p.current_level = 2;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->SkillExperienceValid = 1;
        for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j) c->Slots[j] = THING_NONE;
        c->SkillExperience[18] = 4000;
        skill = csb_v1_runtime_get_champion_skill_level(&p, 0, 18);
        seed = 12345u * UINT32_C(0xbb40e62d) + 11u;
        delay = ((seed >> 8) & 0xffffu) % (unsigned)(skill + 8) + 5u;
        CHECK(csb_v1_runtime_action_window_f0407_pc34(&p, 0) &&
              p.csbwin_random_seed == seed && p.party_state.Event73CountThievesEye == 1 &&
              p.csbwin_character_tail_see_thru_walls == 1,
              "F0407 WINDOW uses native WATER skill and random stream");
        for (int j = 0; j < DM1_EVENT_MAX_COUNT; ++j)
            if (p.timeline_queue.events[j].type == DM1_EVENT_THIEVES_EYE &&
                DM1_MAP_TIME_TIME(p.timeline_queue.events[j].map_time) == delay &&
                DM1_MAP_TIME_MAP(p.timeline_queue.events[j].map_time) == 2) found++;
        CHECK(found == 1, "F0407 WINDOW schedules C73 with source modulo duration");
        CHECK(csb_v1_runtime_action_window_f0407_pc34(&p, 0) &&
              p.party_state.Event73CountThievesEye == 2,
              "F0407 WINDOW stacks independent C73 events");
        p.game_time = 40;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.Event73CountThievesEye == 0 &&
              p.csbwin_character_tail_see_thru_walls == 0,
              "F0257 C73 expires both window counters");
        csb_v1_runtime_cleanup(&p);
    }
}

/* MENU.C F0403/F0407 C033/C034: low mana still schedules a
 * half-duration event; zero mana schedules nothing. */
static void test_csb_f0403_action_shields(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        int success = -1;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v]; p.party_state_valid = 1;
        p.party_state.ChampionCount = p.champion_count = 1;
        p.party_state.ShieldDefense = 12;
        p.party_state.SpellShieldDefense = 50;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100; c->CurrentMana = 3;
        CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 1, &success) &&
              !success && c->CurrentMana == 0 && p.party_state.SpellShieldDefense == 54 &&
              p.party_state.FireShieldDefense == 0 && p.party_state.ShieldDefense == 12,
              "F0403 partial spell shield consumes remaining mana and adds four");
        {
            int before = p.timeline_queue.eventCount;
            CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 0, &success) &&
                  !success && p.timeline_queue.eventCount == before,
                  "F0403 zero mana does not schedule an event");
        }
        c->CurrentMana = 4;
        CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 1, &success) &&
              success && c->CurrentMana == 0 && p.party_state.SpellShieldDefense == 56,
              "F0403 full cast quarters defense above fifty");
        c->CurrentMana = 8;
        CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 0, &success) &&
              success && c->CurrentMana == 4 && p.party_state.FireShieldDefense == 8,
              "F0403 fire shield is independent from spell shield");
        p.game_time = 140;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.SpellShieldDefense == 52 &&
              p.party_state.FireShieldDefense == 8, "C77 expires the partial event only");
        p.game_time = 280;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.SpellShieldDefense == 50 &&
              p.party_state.FireShieldDefense == 0 && p.party_state.ShieldDefense == 12,
              "C77/C78 expire independent native defenses");
        csb_v1_runtime_cleanup(&p);
    }
}

/* MENU.C F0412 C8 -> F0403(no mana), TIMELINE.C F0261 C78.
 * Fire defense is independent of C74 and each event owns its contribution. */
static void test_csb_f0412_fire_shield(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_Champion *c;
        CSB_V1_TorchCastReceiptPc34 receipt;
        int found = 0;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v]; p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.party_state.ShieldDefense = 19;
        p.party_state.FireShieldDefense = 50;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1; c->SkillExperience[15] = 64000;
        c->EnableActionEventIndex = -1;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x69;
        c->Incantation[2] = 0x70; c->Incantation[3] = 0x75; c->SymbolStep = 4;
        CHECK(csb_v1_runtime_cast_fire_shield_pc34(&p, 0, 0x00697075u, 4, 15, 0x7083u,
              &receipt) && receipt.result == 1 && receipt.disabled_ticks == 28 &&
              p.party_state.FireShieldDefense == 55 && p.party_state.ShieldDefense == 19,
              "F0403 adds duration/32 fire defense independently of C74");
        c->Incantation[0] = 0x61; c->Incantation[1] = 0x69;
        c->Incantation[2] = 0x70; c->Incantation[3] = 0x75; c->SymbolStep = 4;
        CHECK(csb_v1_runtime_cast_fire_shield_pc34(&p, 0, 0x00697075u, 4, 15, 0x7083u,
              &receipt) && receipt.result == 1 && p.party_state.FireShieldDefense == 56,
              "F0403 quarters only when existing fire defense exceeds 50");
        for (int i = 0; i < p.timeline_queue.maxEvents; ++i) {
            struct DM1_Event_V1 *e = &p.timeline_queue.events[i];
            if (e->type == DM1_EVENT_FIRESHIELD &&
                dm1v1_event_get_timeline_index(&p.timeline_queue, i) >= 0) ++found;
        }
        CHECK(found == 2, "F0403 schedules independent C78 events");
        p.game_time = 164;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.FireShieldDefense == 51,
              "F0261 subtracts only the first C78 contribution");
        p.game_time = 244;
        CHECK(csb_v1_runtime_tick_v1(&p) && p.party_state.FireShieldDefense == 50 &&
              p.party_state.ShieldDefense == 19, "F0261 restores original fire defense");
        csb_v1_runtime_cleanup(&p);
    }
}

/* MENU.C F0412 C80-C83; PANEL.C F0802 requires the exact decoded
 * action-hand scroll, even when its text is invisible. */
static void test_csb_f0412_magic_map(void)
{
    static const struct {
        uint32_t id;
        uint8_t base;
        uint16_t attributes;
        unsigned duration;
    } spells[] = {
        {0x00687174u, 3, 0x3c04u, 128},
        {0x00687173u, 4, 0x7014u, 72},
        {0x00687172u, 5, 0xc424u, 98},
        {0x006b6f75u, 6, 0x0434u, 128}
    };
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint16_t raw_words[64] = {0};
        uint8_t *raw = (uint8_t *)(void *)raw_words;
        CSB_V1_Champion *c;
        CSB_V1_TorchCastReceiptPc34 receipt;
        char decoded[32];
        memset(&d, 0, sizeof(d));
        d.raw_data = raw; d.raw_size = sizeof(raw_words);
        d.thing_data_bases[THING_TYPE_SCROLL] = 32;
        d.thing_type_counts[THING_TYPE_SCROLL] = 1;
        d.thing_data_bases[THING_TYPE_TEXTSTRING] = 40;
        d.thing_type_counts[THING_TYPE_TEXTSTRING] = 1;
        d.text_data_base = 64; d.text_word_count = 3;
        /* One hidden text string at offset zero. */
        test_put_le16(raw, 64, (12u << 10) | (0u << 5) | 6u);
        test_put_le16(raw, 66, (8u << 10) | (2u << 5) | 12u);
        test_put_le16(raw, 68, (0u << 10) | (15u << 5) | 31u);
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v]; p.dungeon_handle = &d;
        p.party_state_valid = p.csbwin_random_seed_valid = 1;
        p.party_state.ChampionCount = p.champion_count = 1;
        p.party_x = 7; p.party_y = 9; p.current_level = 2; p.party_dir = 3;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1; c->SkillExperience[12] = 64000;
        c->EnableActionEventIndex = -1;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Slots[CSB_V1_SLOT_ACTION_HAND] = (uint16_t)(THING_TYPE_SCROLL << 10);
        CHECK(csb_v1_runtime_decode_scroll_text_pc34(&p,
              c->Slots[CSB_V1_SLOT_ACTION_HAND], decoded, sizeof(decoded)) &&
              strcmp(decoded, "MAGICMAP") == 0, "F0802 decodes the hidden magic-map scroll");
        for (unsigned k = 0; k < sizeof(spells) / sizeof(spells[0]); ++k) {
            uint32_t id = spells[k].id;
            int count = 0;
            c->Incantation[0] = 0x60; c->Incantation[1] = (uint8_t)(id >> 16);
            c->Incantation[2] = (uint8_t)(id >> 8); c->Incantation[3] = (uint8_t)id;
            c->SymbolStep = 4;
            CHECK(csb_v1_runtime_cast_magic_map_pc34(&p, 0, id, spells[k].base,
                  12, spells[k].attributes, &receipt) && receipt.result == 1 &&
                  c->SymbolStep == 0, "F0412 consumes symbols for an authenticated map spell");
            for (int i = 0; i < p.timeline_queue.maxEvents; ++i) {
                struct DM1_Event_V1 *e = &p.timeline_queue.events[i];
                if (e->type == 80 + k &&
                    dm1v1_event_get_timeline_index(&p.timeline_queue, i) >= 0) {
                    ++count;
                    CHECK(e->priority == 0 && DM1_MAP_TIME_TIME(e->map_time) == spells[k].duration,
                          "F0412 schedules the source map expiry");
                }
            }
            CHECK(count == 1, "F0412 owns one expiry for each map spell");
        }
        CHECK(c->MagicMapWizardSpellCount == 1 && c->MagicMapNinjaSpellCount == 1 &&
              c->MagicMapFighterSpellCount == 1 && c->MagicMapPriestSpellDirectionOrdinal == 4 &&
              c->MagicMapPriestLocationWord == (v == 2 ? (7u | (9u << 5) | (2u << 10))
                                                       : ((7u << 11) | (9u << 6) | 2u)),
              "F0412 retains counters and native anchor bitfields");
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6b;
        c->Incantation[2] = 0x6f; c->Incantation[3] = 0x75; c->SymbolStep = 4;
        p.party_x = 8;
        CHECK(csb_v1_runtime_cast_magic_map_pc34(&p, 0, 0x006b6f75u, 6, 12, 0x0434u, &receipt) &&
              receipt.result == 1 && c->MagicMapPriestLocationWord ==
                 (v == 2 ? (8u | (9u << 5) | (2u << 10)) : ((8u << 11) | (9u << 6) | 2u)),
              "F0412 replaces the previous priest anchor");
        {
            int count = 0;
            for (int i = 0; i < p.timeline_queue.maxEvents; ++i)
                if (p.timeline_queue.events[i].type == 83 &&
                    dm1v1_event_get_timeline_index(&p.timeline_queue, i) >= 0) ++count;
            CHECK(count == 1, "F0412 deletes the old C83 before inserting the new one");
        }
        c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x68;
        c->Incantation[2] = 0x71; c->Incantation[3] = 0x74; c->SymbolStep = 4;
        CHECK(csb_v1_runtime_cast_magic_map_pc34(&p, 0, 0x00687174u, 3, 12, 0x3c04u, &receipt) &&
              receipt.result == 3 && c->SymbolStep == 4 && c->MagicMapWizardSpellCount == 1,
              "F0412 missing map retains paid runes and does not apply the spell");
        p.dungeon_handle = NULL; /* The fixture owns the stack dungeon. */
        csb_v1_runtime_cleanup(&p);
    }
}

/* TIMELINE.C F0261:2002-2013. Independent caster counters are
 * decremented in source byte arithmetic; C83 clears direction only. */
static void test_csb_magic_map_expiry(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_Champion *c;
    struct DM1_Event_V1 event;
    csb_v1_runtime_init(&p, NULL);
    p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 2;
    c = &p.party_state.Champions[1];
    c->MagicMapWizardSpellCount = 2;
    c->MagicMapNinjaSpellCount = 1;
    c->MagicMapFighterSpellCount = 3;
    c->MagicMapPriestSpellDirectionOrdinal = 4;
    c->MagicMapPriestLocationWord = 0x1234;
    memset(&event, 0, sizeof(event));
    event.priority = 1;
    event.map_time = DM1_MAP_TIME_MAKE(0, 0);
    for (int type = 80; type <= 83; ++type) {
        event.type = (uint8_t)type;
        CHECK(dm1v1_event_add(&p.timeline_queue, &event) >= 0,
              "native magic-map expiry admitted");
    }
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          c->MagicMapWizardSpellCount == 1 && c->MagicMapNinjaSpellCount == 0 &&
          c->MagicMapFighterSpellCount == 2 &&
          c->MagicMapPriestSpellDirectionOrdinal == 0 &&
          c->MagicMapPriestLocationWord == 0x1234 &&
          p.party_state.Champions[0].MagicMapWizardSpellCount == 0,
          "F0261 C80-C83 expire only the selected caster's map state");
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_c70_light_decay(void)
{
    {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        struct DM1_Event_V1 event;
        memset(&dungeon, 0, sizeof(dungeon));
        dungeon.level_count = 1;
        dungeon.map_difficulty[0] = 1;
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.variant_id = CSB_V1_VARIANT_ST20_EN;
        profile.party_state_valid = 1;
        profile.party_state.MagicalLightAmount = 26;
        profile.dungeon_view_palette_index = 3;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_LIGHT;
        event.map_time = DM1_MAP_TIME_MAKE(0, 0);
        event.b_mapX = 0xff;
        event.b_mapY = 0xff; /* -1: final light step */
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "C70 palette fixture queued");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.party_state.MagicalLightAmount == 21 &&
              profile.dungeon_view_palette_index == 4,
              "C70 refreshes F0337 palette after final light decay");
        profile.dungeon_handle = NULL; /* borrowed stack fixture */
        csb_v1_runtime_cleanup(&profile);
    }
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    size_t i;
    int sign;
    for (i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        for (sign = -1; sign <= 1; sign += 2) {
            CSB_V1_RuntimeProfile profile;
            struct DM1_Event_V1 event;
            unsigned word = (unsigned)(sign * 3) & 0xffffu;
            int big = variants[i] != CSB_V1_VARIANT_FMTOWNS_EN;
            int tick;
            csb_v1_runtime_init(&profile, NULL);
            profile.variant_id = variants[i];
            profile.party_state_valid = 1;
            profile.party_state.MagicalLightAmount = 100;
            memset(&event, 0, sizeof(event));
            event.type = DM1_EVENT_LIGHT;
            event.map_time = DM1_MAP_TIME_MAKE(0, 0);
            event.b_mapX = (uint8_t)(big ? word >> 8 : word);
            event.b_mapY = (uint8_t)(big ? word : word >> 8);
            CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
                  "C70 source event is queued");
            CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.MagicalLightAmount == 100 + sign * 12 &&
                  profile.timeline_queue.eventCount == 1,
                  "F0257 applies only the 3-to-2 light difference");
            for (tick = 0; tick < 8; ++tick) csb_v1_runtime_tick_v1(&profile);
            CHECK(profile.party_state.MagicalLightAmount == 100 + sign * 24 &&
                  profile.timeline_queue.eventCount == 0,
                  "F0257 requeues every four ticks through power one");
        }
    }
}

static void test_csb_invisibility_expiry_marks_champion_icons(void)
{
    CSB_V1_RuntimeProfile p;
    struct DM1_Event_V1 event;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 2;
    p.csbwin_character_tail_invisible = 2;
    p.party_state.Champions[0].Attributes = 0;
    p.party_state.Champions[1].Attributes = 0;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_INVISIBILITY;
    event.map_time = DM1_MAP_TIME_MAKE(0, 0);
    CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0,
          "C71 first expiry queued");
    event.map_time = DM1_MAP_TIME_MAKE(0, 1);
    CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0,
          "C71 final expiry queued");
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          !(p.party_state.Champions[0].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) &&
          !(p.party_state.Champions[1].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON),
          "C71 overlapping expiry leaves champion icons unchanged");
    CHECK(csb_v1_runtime_tick_v1(&p) &&
          (p.party_state.Champions[0].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) &&
          (p.party_state.Champions[1].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON),
          "C71 final expiry marks every champion icon for redraw");
}

static void test_csb_overlapping_spell_expiry(void)
{
    static const int types[] = {
        DM1_EVENT_INVISIBILITY, DM1_EVENT_THIEVES_EYE, DM1_EVENT_FOOTPRINTS
    };
    size_t i;
    for (i = 0; i < sizeof(types) / sizeof(types[0]); ++i) {
        CSB_V1_RuntimeProfile profile;
        struct DM1_Event_V1 event;
        uint8_t *count;
        csb_v1_runtime_init(&profile, NULL);
        count = i == 0 ? &profile.csbwin_character_tail_invisible :
            i == 1 ? &profile.csbwin_character_tail_see_thru_walls :
                     &profile.csbwin_character_tail_magic_footprints_active;
        *count = 2;
        memset(&event, 0, sizeof(event));
        event.type = (uint8_t)types[i];
        event.map_time = DM1_MAP_TIME_MAKE(0, 0);
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "first overlapping spell expiry is queued");
        event.map_time = DM1_MAP_TIME_MAKE(0, 1);
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "second overlapping spell expiry is queued");
        csb_v1_runtime_tick_v1(&profile);
        CHECK(*count == 1, "first expiry preserves the other active effect");
        csb_v1_runtime_tick_v1(&profile);
        CHECK(*count == 0, "second expiry removes the final active effect");
    }
}

static void test_timeline_events_fire_before_game_time_increment(void)
{
    CSB_V1_RuntimeProfile profile;
    struct DM1_Event_V1 ev;
    struct DM1_TickDispatchResult_V1 dispatch;

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_PLAY_SOUND;
    ev.map_time = DM1_MAP_TIME_MAKE(0, 1);
    ev.b_mapX = 7;
    ev.b_mapY = 8;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "CSB runtime accepts a queued V1 timeline event");

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_DOOR_ANIMATION;
    ev.map_time = DM1_MAP_TIME_MAKE(0, 2);
    ev.b_mapX = 9;
    ev.b_mapY = 10;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "CSB runtime accepts a second boundary event");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first tick fires while game_time is still zero");
    CHECK(profile.game_time == 1U,
          "first tick increments game_time after timeline processing");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 0,
          "event scheduled for time 1 does not fire at pre-increment time 0");
    CHECK(profile.timeline_queue.eventCount == 2,
          "both boundary events remain queued after tick zero processing");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second tick processes pre-increment game_time 1");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1,
          "event scheduled for time 1 fires before game_time advances to 2");
    CHECK(dispatch.records[0].dispatchKind == DM1_DISPATCH_SOUND,
          "time 1 event dispatches through the sound event boundary");
    CHECK(dispatch.records[0].mapX == 7 && dispatch.records[0].mapY == 8,
          "time 1 dispatch preserves event coordinates");
    CHECK(profile.game_time == 2U,
          "second tick increments game_time after event dispatch");
    CHECK(profile.timeline_queue.eventCount == 1,
          "future time 2 event remains queued after the time 1 boundary");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "third tick processes pre-increment game_time 2");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1,
          "event scheduled for time 2 fires on the next boundary");
    CHECK(dispatch.records[0].dispatchKind == DM1_DISPATCH_DOOR_ANIMATION,
          "time 2 event dispatches through the door-animation boundary");
    CHECK(profile.timeline_dispatch_count == 2U,
          "CSB runtime records the cumulative timeline dispatch count");
    CHECK(profile.timeline_queue.eventCount == 0,
          "timeline queue is empty after both boundary events fire");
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

static void make_real_format_sensor_dungeon(CSB_V1_DungeonData *dungeon,
                                            uint8_t *raw,
                                            size_t raw_size,
                                            int sensor_x,
                                            int sensor_y,
                                            uint8_t sensor_square,
                                            uint16_t sensor_type_data,
                                            uint16_t sensor_flags,
                                            uint16_t sensor_target);
static uint16_t make_sensor_target(int x, int y, int cell);

static void make_c38_giggler_steal_fixture(CSB_V1_RuntimeProfile *profile,
                                           CSB_V1_DungeonData *dungeon,
                                           uint8_t *raw,
                                           size_t raw_size,
                                           uint32_t game_time)
{
    struct DM1_Event_V1 ev;
    int i;

    make_real_format_square_event_dungeon(dungeon, raw, raw_size);
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[4] = 82;
    dungeon->thing_type_counts[4] = 1;
    dungeon->thing_data_bases[5] = 98;
    dungeon->thing_type_counts[5] = 2;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 2u;     /* C02 Giggler */
    raw[87] = 0xffu;  /* single centered creature */
    test_put_le16(raw, 88, 39u);
    test_put_le16(raw, 96, (uint16_t)((2u << 8) | 6u));
    /* C6 attack, one creature already facing the adjacent party. */
    test_put_le16(raw, 98, 0xfffeu);
    test_put_le16(raw, 102, 0xfffeu);

    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_seed = 0xC5B10742u;
    /* Synthetic fixture for the generic G0025 slot-table path. */
    profile->variant_id = CSB_V1_VARIANT_UNKNOWN;
    profile->csbwin_random_seed_valid = 1;
    profile->csbwin_random_seed = game_time * UINT32_C(2654435761);
    profile->dungeon_handle = dungeon;
    profile->current_level = 0;
    profile->party_x = 1;
    profile->party_y = 2;
    profile->game_time = game_time;
    profile->timeline_queue.gameTick = game_time;
    profile->champion_count = 1;
    profile->party_state_valid = 1;
    profile->party_state.ChampionCount = 1;
    profile->party_state.LeaderIndex = 0;
    profile->leader_index = 0;
    profile->party_state.Champions[0].CurrentHealth = 500;
    profile->party_state.Champions[0].MaximumHealth = 500;
    profile->party_state.Champions[0].Attributes = 0;
    profile->party_state.Champions[0].Cell = 0;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile->party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile->party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile->party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    profile->party_state.Champions[0]
        .Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] = 1;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) {
        profile->party_state.Champions[0].Slots[i] = 0xffffu;
    }
    /* Two zero-subtype junk objects each weigh one F0140 load unit. */
    profile->party_state.Champions[0].Load = 2;
    /* ReDMCSB DATA.C G0025 lines 244-251 targets C10_SLOT_NECK (10) and
     * C11_SLOT_POUCH_1 (11) from steal counters 0/4 and 1; CSBWin
     * Monster.cpp::StealFromCharacter keeps the same slot numbering
     * (neck = Possession(10), pouch = Possession(11)/Possession(6)). */
    profile->party_state.Champions[0].Slots[11 /* C11_SLOT_POUCH_1 */] =
        (uint16_t)(5u << 10);
    profile->party_state.Champions[0].Slots[10 /* C10_SLOT_NECK */] =
        (uint16_t)((5u << 10) | 1u);

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
    ev.map_time = DM1_MAP_TIME_MAKE(0, game_time);
    ev.b_mapX = 1;
    ev.b_mapY = 1;
    (void)csb_v1_runtime_add_timeline_event(profile, &ev);
}

static void queue_square_event(CSB_V1_RuntimeProfile *profile,
                               int event_type,
                               int effect,
                               int x,
                               int y)
{
    struct DM1_Event_V1 ev;

    memset(&ev, 0, sizeof(ev));
    ev.type = (uint8_t)event_type;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile ? profile->game_time : 0);
    ev.b_mapX = (uint8_t)x;
    ev.b_mapY = (uint8_t)y;
    ev.c_effect = (uint8_t)effect;
    CHECK(csb_v1_runtime_add_timeline_event(profile, &ev) >= 0,
          "CSB runtime accepts a queued square event");
}

static void queue_square_cell_event(CSB_V1_RuntimeProfile *profile,
                                    int event_type,
                                    int effect,
                                    int x,
                                    int y,
                                    int cell)
{
    struct DM1_Event_V1 ev;

    memset(&ev, 0, sizeof(ev));
    ev.type = (uint8_t)event_type;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile ? profile->game_time : 0);
    ev.b_mapX = (uint8_t)x;
    ev.b_mapY = (uint8_t)y;
    ev.c_cell = (uint8_t)cell;
    ev.c_effect = (uint8_t)effect;
    CHECK(csb_v1_runtime_add_timeline_event(profile, &ev) >= 0,
          "CSB runtime accepts a queued square event");
}

static void queue_explosion_advance_event(CSB_V1_RuntimeProfile *profile,
                                          const struct TimelineEvent_Compat *timeline_event)
{
    struct DM1_Event_V1 ev;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_EXPLOSION;
    ev.map_time = DM1_MAP_TIME_MAKE(
        timeline_event ? timeline_event->mapIndex : 0,
        timeline_event ? timeline_event->fireAtTick : 0);
    ev.priority = (uint8_t)(timeline_event ? timeline_event->aux0 : 0);
    ev.b_mapX = (uint8_t)(timeline_event ? timeline_event->mapX : 0);
    ev.b_mapY = (uint8_t)(timeline_event ? timeline_event->mapY : 0);
    ev.c_cell = (uint8_t)(timeline_event ? timeline_event->cell : 0);
    ev.c_effect = (uint8_t)(timeline_event ? timeline_event->aux1 : 0);
    CHECK(csb_v1_runtime_add_timeline_event(profile, &ev) >= 0,
          "CSB runtime accepts a queued C25 explosion event");
}

static void queue_projectile_move_event(CSB_V1_RuntimeProfile *profile,
                                        const struct TimelineEvent_Compat *timeline_event)
{
    struct DM1_Event_V1 ev;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_MOVE_PROJECTILE;
    ev.map_time = DM1_MAP_TIME_MAKE(
        timeline_event ? timeline_event->mapIndex : 0,
        timeline_event ? timeline_event->fireAtTick : 0);
    ev.priority = (uint8_t)(timeline_event ? timeline_event->aux0 : 0);
    ev.b_mapX = (uint8_t)(timeline_event ? timeline_event->mapX : 0);
    ev.b_mapY = (uint8_t)(timeline_event ? timeline_event->mapY : 0);
    ev.c_cell = (uint8_t)(timeline_event ? timeline_event->cell : 0);
    ev.c_effect = (uint8_t)(timeline_event ? timeline_event->aux3 : 0);
    CHECK(csb_v1_runtime_add_timeline_event(profile, &ev) >= 0,
          "CSB runtime accepts a queued C49 projectile event");
}

static void queue_future_creature_event(CSB_V1_RuntimeProfile *profile,
                                        int event_type,
                                        int x,
                                        int y,
                                        uint32_t fire_at_tick)
{
    struct DM1_Event_V1 ev;

    memset(&ev, 0, sizeof(ev));
    ev.type = (uint8_t)event_type;
    ev.map_time = DM1_MAP_TIME_MAKE(0, fire_at_tick);
    ev.priority = 17u;
    ev.b_mapX = (uint8_t)x;
    ev.b_mapY = (uint8_t)y;
    CHECK(csb_v1_runtime_add_timeline_event(profile, &ev) >= 0,
          "CSB runtime accepts a queued future creature event");
}

static int find_queued_event_type(const CSB_V1_RuntimeProfile *profile,
                                  int event_type)
{
    int i;

    if (!profile) return -1;
    for (i = 0; i < profile->timeline_queue.eventCount; ++i) {
        int event_index = profile->timeline_queue.timeline[i];
        if (event_index >= 0 &&
            event_index < DM1_EVENT_MAX_COUNT &&
            profile->timeline_queue.events[event_index].type ==
                (uint8_t)event_type) {
            return event_index;
        }
    }
    return -1;
}

static int find_queued_group_boundary(const CSB_V1_RuntimeProfile *profile)
{
    int index = find_queued_event_type(profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    return index >= 0 ? index :
        find_queued_event_type(profile, DM1_EVENT_UPDATE_ASPECT_GROUP);
}

static uint32_t queued_group_behavior_deadline(
    const struct DM1_Event_V1 *event)
{
    uint32_t time;
    if (!event) return 0u;
    time = DM1_MAP_TIME_TIME(event->map_time);
    return event->type == DM1_EVENT_UPDATE_ASPECT_GROUP
        ? time + event->c_effect : time;
}

static int find_last_queued_event_type(const CSB_V1_RuntimeProfile *profile,
                                       int event_type)
{
    int i;

    if (!profile) return -1;
    for (i = profile->timeline_queue.eventCount - 1; i >= 0; --i) {
        int event_index = profile->timeline_queue.timeline[i];
        if (event_index >= 0 &&
            event_index < DM1_EVENT_MAX_COUNT &&
            profile->timeline_queue.events[event_index].type ==
                (uint8_t)event_type) {
            return event_index;
        }
    }
    return -1;
}

static int count_queued_event_type(const CSB_V1_RuntimeProfile *profile,
                                   int event_type)
{
    int i;
    int count = 0;

    if (!profile) return 0;
    for (i = 0; i < profile->timeline_queue.eventCount; ++i) {
        int event_index = profile->timeline_queue.timeline[i];
        if (event_index >= 0 &&
            event_index < DM1_EVENT_MAX_COUNT &&
            profile->timeline_queue.events[event_index].type ==
                (uint8_t)event_type) {
            count++;
        }
    }
    return count;
}

static void seed_test_active_group_target(
    CSB_V1_RuntimeProfile *profile,
    uint16_t group_thing,
    int map_x,
    int map_y,
    int target_x,
    int target_y,
    int direction)
{
    CSB_V1_RuntimeActiveGroupState *state;
    int slot;

    if (!profile || profile->active_group_state_count >=
            CSB_V1_RUNTIME_ACTIVE_GROUP_CAP) return;
    slot = profile->active_group_state_count++;
    state = &profile->active_group_state[slot];
    memset(state, 0, sizeof(*state));
    state->valid = 1;
    state->group_thing = group_thing;
    state->map_index = 0;
    state->map_x = map_x;
    state->map_y = map_y;
    state->prior_map_x = map_x;
    state->prior_map_y = map_y;
    state->home_map_x = map_x;
    state->home_map_y = map_y;
    state->target_map_x = target_x;
    state->target_map_y = target_y;
    state->last_move_time = profile->game_time - 127u;
    direction &= 3;
    state->directions = (uint16_t)(direction | (direction << 2) |
                                   (direction << 4) | (direction << 6));
}

static int count_queued_c37_at(const CSB_V1_RuntimeProfile *profile,
                               int map_index,
                               int map_x,
                               int map_y)
{
    int i;
    int count = 0;

    if (!profile) return 0;
    for (i = 0; i < profile->timeline_queue.eventCount; ++i) {
        int event_index = profile->timeline_queue.timeline[i];
        const struct DM1_Event_V1 *event;

        if (event_index < 0 || event_index >= DM1_EVENT_MAX_COUNT) continue;
        event = &profile->timeline_queue.events[event_index];
        if ((event->type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP ||
             event->type == DM1_EVENT_UPDATE_ASPECT_GROUP) &&
            DM1_MAP_TIME_MAP(event->map_time) == (uint32_t)map_index &&
            event->b_mapX == (uint8_t)map_x &&
            event->b_mapY == (uint8_t)map_y) {
            count++;
        }
    }
    return count;
}

static int find_live_explosion_type(const CSB_V1_RuntimeProfile *profile,
                                    int explosion_type)
{
    int i;

    if (!profile) return -1;
    for (i = 0; i < EXPLOSION_LIST_CAPACITY; ++i) {
        if (profile->explosions.entries[i].reserved0 != 0 &&
            profile->explosions.entries[i].explosionType == explosion_type) {
            return i;
        }
    }
    return -1;
}

static uint32_t expected_c38_seed(uint32_t game_time,
                                  int map_x,
                                  int map_y,
                                  int creature_type,
                                  int creature_index,
                                  int champion_index)
{
    uint32_t seed;

    seed = 0xC5B1C038u ^
           (game_time * 1103515245u) ^
           ((uint32_t)(map_x & 0xFF) << 24) ^
           ((uint32_t)(map_y & 0xFF) << 16) ^
           ((uint32_t)(creature_type & 0xFF) << 8) ^
           (uint32_t)((creature_index & 0x03) |
                      ((champion_index & 0x03) << 2));
    return (seed != 0u) ? seed : 1u;
}

static int test_c38_resolve_native_damage(
    void *context, int attack, int wounds, int type,
    struct RngState_Compat *rng, DM1ChampionDamageResult_Compat *out)
{
    CSB_V1_RuntimeProfile *p = context;
    struct CombatantChampionSnapshot_Compat defender;
    int calls = 0;
    memset(out, 0, sizeof(*out));
    memset(&defender, 0, sizeof(defender));
    defender.statisticVitality = p->party_state.Champions[0].Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR];
    defender.statisticAntifire = p->party_state.Champions[0].Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR];
    defender.statisticAntimagic = p->party_state.Champions[0].Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_CUR];
    defender.statisticWisdom = p->party_state.Champions[0].Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR];
    defender.separateBodyShield = 1;
    if (!csb_v1_runtime_scale_champion_damage_f0321(p, 0, type, attack, wounds,
            &defender, rng, &out->damage, &out->rngCallCount)) return 0;
    if (out->damage > 0 && type != COMBAT_ATTACK_NORMAL) {
        if (!F0739c_COMBAT_SelectChampionWoundsF0321ForSourceRng_Compat(
                out->damage, wounds, &defender, rng, &out->wounds, &calls)) return 0;
        out->rngCallCount += calls;
    }
    return 1;
}

static int expected_c38_native_combat_damage(
    const CSB_V1_Champion *champion,
    int champion_index,
    uint32_t random_seed,
    int map_x,
    int map_y,
    int creature_type,
    int creature_index,
    int *out_wounds,
    int *out_poison,
    int *out_luck,
    int source_dexterity,
    int doubled_map_difficulty,
    int creature_difficulty)
{
    const struct CreatureBehaviorProfile_Compat *profile;
    struct CombatantCreatureSnapshot_Compat attacker;
    struct CombatantChampionSnapshot_Compat defender;
    struct CombatResult_Compat result;
    struct RngState_Compat rng;
    int parry_level;
    CSB_V1_RuntimeProfile native;
    DM1CreatureMeleePostlude_Compat postlude;

    (void)map_x;
    (void)map_y;
    profile = CREATURE_GetProfile_Compat(creature_type);
    if (out_wounds) *out_wounds = 0;
    if (out_poison) *out_poison = 0;
    if (!champion || !profile) return -1;

    memset(&attacker, 0, sizeof(attacker));
    attacker.creatureType = creature_type;
    attacker.attack = profile->baseAttack;
    attacker.defense = profile->baseDefense;
    attacker.dexterity = profile->dexterity;
    attacker.baseHealth = profile->baseHealth;
    attacker.poisonAttack = profile->poisonAttack;
    attacker.attackType = profile->attackType;
    attacker.attributes = profile->attributes;
    attacker.woundProbabilities = profile->woundProbabilities;
    attacker.properties = profile->properties;
    attacker.creatureIndex = creature_index;
    attacker.doubledMapDifficulty = doubled_map_difficulty;
    attacker.creatureDifficulty = creature_difficulty;

    memset(&defender, 0, sizeof(defender));
    defender.championIndex = champion_index;
    defender.currentHealth = champion->CurrentHealth;
    defender.dexterity =
        (int)champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR];
    defender.statisticVitality =
        (int)champion->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR];
    defender.statisticAntifire =
        (int)champion->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR];
    defender.statisticAntimagic =
        (int)champion->Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_CUR];
    defender.statisticWisdom =
        (int)champion->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR];
    defender.statisticLuck =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR];
    defender.statisticLuckMax =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX];
    defender.statisticLuckMin =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MIN];
    parry_level = (int)champion->Skills[7];
    if (parry_level < 1) parry_level = 1;
    if (parry_level > 16) parry_level = 16;
    defender.skillLevelParry = parry_level;

    (void)F0730_COMBAT_RngInit_Compat(
        &rng,
        random_seed);
    csb_v1_runtime_init(&native, NULL);
    native.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    native.party_state_valid = 1;
    native.party_state.ChampionCount = 1;
    native.party_state.Champions[0] = *champion;
    if (source_dexterity && attacker.dexterity != 255) {
        /* CHAMPION.C F0311: A35 evaluates the lower bound first.
         * Compute the source expression independently of the CSB helper. */
        int dex = champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] +
                  F0732_COMBAT_RngRandom_Compat(&rng, 8);
        unsigned max_load = csb_v1_runtime_champion_maximum_load_pc34_compat(&native, 0);
        dex -= (int)(((long)(dex >> 1) * champion->Load) / max_load);
        if (dex < 2) dex = 2;
        int lower = 1 + F0732_COMBAT_RngRandom_Compat(&rng, 8);
        int upper = 100 - F0732_COMBAT_RngRandom_Compat(&rng, 8);
        dex >>= 1;
        if (dex < lower) dex = lower;
        if (dex > upper) dex = upper;
        defender.dexterity = dex;
    }
    if (!F0736_COMBAT_ResolveCreatureMeleeForSource_Compat(
            &attacker, &defender, &rng, &result,
            test_c38_resolve_native_damage, &native, &postlude)) {
        return -1;
    }
    if (out_luck) *out_luck = defender.statisticLuck;
    if (out_wounds) *out_wounds = result.woundMaskAdded;
    if (out_poison) *out_poison = postlude.poisonTriggered ? attacker.poisonAttack : 0;
    return (result.outcome == COMBAT_OUTCOME_HIT_DAMAGE &&
            result.damageApplied > 0)
        ? result.damageApplied
        : 0;
}
static int expected_c38_shared_combat_damage(
    const CSB_V1_Champion *champion,
    int champion_index,
    uint32_t game_time,
    int map_x,
    int map_y,
    int creature_type,
    int creature_index,
    int *out_wounds,
    int *out_poison)
{
    const struct CreatureBehaviorProfile_Compat *profile;
    struct CombatantCreatureSnapshot_Compat attacker;
    struct CombatantChampionSnapshot_Compat defender;
    struct CombatResult_Compat result;
    struct RngState_Compat rng;
    int parry_level;

    profile = CREATURE_GetProfile_Compat(creature_type);
    if (out_wounds) *out_wounds = 0;
    if (out_poison) *out_poison = 0;
    if (!champion || !profile) return -1;

    memset(&attacker, 0, sizeof(attacker));
    attacker.creatureType = creature_type;
    attacker.attack = profile->baseAttack;
    attacker.defense = profile->baseDefense;
    attacker.dexterity = profile->dexterity;
    attacker.baseHealth = profile->baseHealth;
    attacker.poisonAttack = profile->poisonAttack;
    attacker.attackType = profile->attackType;
    attacker.attributes = profile->attributes;
    attacker.woundProbabilities = profile->woundProbabilities;
    attacker.properties = profile->properties;
    attacker.creatureIndex = creature_index;

    memset(&defender, 0, sizeof(defender));
    defender.championIndex = champion_index;
    defender.currentHealth = champion->CurrentHealth;
    defender.dexterity =
        (int)champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR];
    defender.statisticVitality =
        (int)champion->Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR];
    defender.statisticAntifire =
        (int)champion->Statistics[CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR];
    defender.statisticAntimagic =
        (int)champion->Statistics[CSB_V1_STAT_ANTIMAGIC][CSB_V1_STAT_CUR];
    defender.statisticWisdom =
        (int)champion->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR];
    defender.statisticLuck =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR];
    defender.statisticLuckMax =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX];
    defender.statisticLuckMin =
        (int)champion->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MIN];
    parry_level = (int)champion->Skills[7];
    if (parry_level < 1) parry_level = 1;
    if (parry_level > 16) parry_level = 16;
    defender.skillLevelParry = parry_level;

    (void)F0730_COMBAT_RngInit_Compat(
        &rng,
        expected_c38_seed(
            game_time,
            map_x,
            map_y,
            creature_type,
            creature_index,
            champion_index));
    if (!F0736_COMBAT_ResolveCreatureMelee_Compat(
            &attacker,
            &defender,
            &rng,
            &result)) {
        return -1;
    }
    if (out_wounds) *out_wounds = result.woundMaskAdded;
    if (out_poison) *out_poison = result.poisonAttackPending;
    return (result.outcome == COMBAT_OUTCOME_HIT_DAMAGE &&
            result.damageApplied > 0)
        ? result.damageApplied
        : 0;
}

static void test_csb_f0311_dexterity(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *champion;
    int variant;
    const int variants[] = {CSB_V1_VARIANT_ST21_EN,
                            CSB_V1_VARIANT_FMTOWNS_EN,
                            CSB_V1_VARIANT_FMTOWNS_JA,
                            CSB_V1_VARIANT_AMIGA31_EN};
    csb_v1_runtime_init(&profile, NULL);
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.csbwin_party_sleeping = 1;
    champion = &profile.party_state.Champions[0];
    memset(champion->Slots, 0xff, sizeof(champion->Slots));
    champion->Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 30;
    champion->Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] = 0;
    champion->MaximumStamina = champion->CurrentStamina = 100;
    champion->Load = 0;
    for (variant = 0; variant < 4; variant++) {
        struct RngState_Compat rng;
        uint32_t expected_seed = 1u;
        int dexterity, lower, upper;
        profile.variant_id = variants[variant];
        rng.seed = expected_seed;
        dexterity = test_source_random(&expected_seed, 8);
        if (variant != 0 && dexterity < 2) dexterity = 2;
        dexterity >>= 1;
        if (variant < 3) {
            upper = 100 - test_source_random(&expected_seed, 8);
            lower = 1 + test_source_random(&expected_seed, 8);
        } else {
            lower = 1 + test_source_random(&expected_seed, 8);
            upper = 100 - test_source_random(&expected_seed, 8);
        }
        dexterity >>= 1;
        if (dexterity < lower) dexterity = lower;
        if (dexterity > upper) dexterity = upper;
        CHECK(csb_v1_runtime_champion_dexterity_pc34_compat(
                  &profile, 0, &rng) == dexterity,
              "F0311 applies variant-specific bounds and rest");
        CHECK(rng.seed == expected_seed, "F0311 consumes three source rolls");
    }
}

static void test_f0249_audible_teleporter_moves_object_silently(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[5] = 152;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x10u);
    raw[real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 62, 0);
    test_put_le16(raw, 64, 1);
    test_put_le16(raw, 120, (uint16_t)(1u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 136, (uint16_t)(5u << 10));
    test_put_le16(raw, 138, (uint16_t)(2u | (1u << 5) | (2u << 13) | 0x8000u));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 0;
    queue_square_event(&p, DM1_EVENT_TELEPORTER, DM1_EFFECT_SET, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          test_get_le16(raw, 122) == (uint16_t)(5u << 10),
          "F0249 moves an ordinary object through an audible teleporter");
    CHECK(p.audio_runtime.totalRequests == 0,
          "F0267 does not request teleporter buzz for an ordinary object");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0267_initial_stairs_cell(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(0, 1)] = (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 1)] = (uint8_t)((3u << 5) | 0x04u | 0x10u);
    raw[real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 2);
    test_put_le16(raw, 120, (uint16_t)(5u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    CHECK(csb_v1_runtime_f0267_move_original_object(
              &p, (uint16_t)(5u << 10), 0, 0, 1, 0, 1, 1) == 1 &&
          test_get_le16(raw, 124) == (uint16_t)(5u << 10),
          "F0267 initial stairs use the opposite exit direction for the cell");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0267_initial_stairs_skips_intermediate_sensor(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(0, 0)] = 0x30u;
    raw[real_format_square_offset(0, 1)] = 0x30u;
    raw[real_format_square_offset(0, 2)] = 6u << 5;
    raw[real_format_square_offset(1, 1)] = (3u << 5) | 0x14u;
    raw[real_format_square_offset(2, 1)] = (5u << 5) | 0x18u;
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 2);
    test_put_le16(raw, 64, 3);
    test_put_le16(raw, 120, 0xfffeu);
    test_put_le16(raw, 122, (uint16_t)(5u << 10));
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 126, (uint16_t)(1u << 10));
    test_put_le16(raw, 136, (uint16_t)(3u << 10));
    test_put_le16(raw, 138, (uint16_t)(2u << 13));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 160, 0xfffeu);
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (uint16_t)((DM1_EFFECT_SET << 3) | 0x40u));
    test_put_le16(raw, 166, make_sensor_target(0, 2, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    CHECK(csb_v1_runtime_f0267_move_original_object(
              &p, (uint16_t)(5u << 10), 0, 0, 1, 0, 1, 1) == 1 &&
          test_get_le16(raw, 120) == (uint16_t)(5u << 10),
          "F0267 initial stairs resolve the following teleporter");
    CHECK(p.audio_runtime.totalRequests == 0 &&
          !(raw[real_format_square_offset(0, 2)] & 0x04u),
          "F0267 does not notify a sensor on the intermediate stair exit");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0267_teleporter_stairs_skips_intermediate_sensor(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(0, 0)] = (uint8_t)(6u << 5);
    raw[real_format_square_offset(0, 1)] = (uint8_t)((5u << 5) | 0x10u);
    raw[real_format_square_offset(1, 1)] = (uint8_t)((3u << 5) | 0x04u | 0x10u);
    raw[real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 2);
    test_put_le16(raw, 120, (uint16_t)(1u << 10));
    test_put_le16(raw, 122, (uint16_t)(3u << 10));
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 136, (uint16_t)(5u << 10));
    test_put_le16(raw, 138, (uint16_t)(1u | (1u << 5) | (2u << 13)));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 160, 0xfffeu);
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (uint16_t)((DM1_EFFECT_SET << 3) | 0x40u));
    test_put_le16(raw, 166, make_sensor_target(0, 0, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    queue_square_event(&p, DM1_EVENT_TELEPORTER, DM1_EFFECT_SET, 0, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          test_get_le16(raw, 124) == (uint16_t)(5u << 10),
          "F0267 resolves stairs and rotates the cell using the opposite exit direction");
    CHECK(p.audio_runtime.totalRequests == 0 &&
          !(raw[real_format_square_offset(0, 0)] & 0x04u),
          "F0267 does not trigger a sensor on a traversed stair square");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0267_object_chain_edition_limit(void)
{
    const int variants[3] = { CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN };
    for (int v = 0; v < 3; ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[4096];
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 16;
        dungeon.level_heights[0] = 8;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.level_offsets[0] = 256;
        dungeon.square_first_thing_base = 512;
        dungeon.square_first_thing_count = 102;
        dungeon.thing_data_bases[1] = 1024;
        dungeon.thing_type_counts[1] = 101;
        dungeon.thing_data_bases[5] = 2048;
        dungeon.thing_type_counts[5] = 1;
        for (int x = 0; x < 16; ++x) test_put_le16(raw, 60 + x * 2, x * 8);
        for (int i = 0; i <= 101; ++i) {
            raw[256 + i] = (uint8_t)((i < 101 ? 5u : 1u) << 5 | 0x10u | (i > 0 && i < 101 ? 8u : 0u));
            test_put_le16(raw, 512 + i * 2,
                i < 101 ? (uint16_t)((1u << 10) | i) : 0xfffeu);
            if (i < 101) {
                int next = i + 1;
                test_put_le16(raw, 1024 + i * 6, i == 0 ? (uint16_t)(5u << 10) : 0xfffeu);
                test_put_le16(raw, 1026 + i * 6,
                    (uint16_t)((next / 8) | ((next % 8) << 5) | (1u << 10) | (2u << 13)));
                test_put_le16(raw, 1028 + i * 6, 0);
            }
        }
        test_put_le16(raw, 2048, 0xfffeu);
        test_put_le16(raw, 2050, 0);
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = 15;
        p.party_y = 7;
        queue_square_event(&p, DM1_EVENT_TELEPORTER, DM1_EFFECT_SET, 0, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              (v < 2
               ? test_get_le16(raw, 512 + 101 * 2) == (uint16_t)(5u << 10 | 1u << 14)
               : test_get_le16(raw, 1024 + 99 * 6) == (uint16_t)(5u << 10 | 3u << 14)),
              "F0267 applies the edition chain limit and rotates each hop");
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_f0267_public_chain_edition_limit(void)
{
    const int variants[3] = { CSB_V1_VARIANT_ST21_EN, CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN };
    for (int v = 0; v < 3; ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[4096];
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 16;
        dungeon.level_heights[0] = 8;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.level_offsets[0] = 256;
        dungeon.square_first_thing_base = 512;
        dungeon.square_first_thing_count = 102;
        dungeon.thing_data_bases[1] = 1024;
        dungeon.thing_type_counts[1] = 101;
        dungeon.thing_data_bases[5] = 2048;
        dungeon.thing_type_counts[5] = 1;
        for (int x = 0; x < 16; ++x) test_put_le16(raw, 60 + x * 2, x * 8);
        for (int i = 0; i <= 101; ++i) {
            raw[256 + i] = (uint8_t)((i < 101 ? 5u : 1u) << 5 | 0x10u | (i > 0 && i < 101 ? 8u : 0u));
            test_put_le16(raw, 512 + i * 2,
                i < 101 ? (uint16_t)((1u << 10) | i) : 0xfffeu);
            if (i < 101) {
                int next = i + 1;
                test_put_le16(raw, 1024 + i * 6, i == 0 ? (uint16_t)(5u << 10) : 0xfffeu);
                test_put_le16(raw, 1026 + i * 6,
                    (uint16_t)((next / 8) | ((next % 8) << 5) | (1u << 10) | (2u << 13)));
                test_put_le16(raw, 1028 + i * 6, 0);
            }
        }
        test_put_le16(raw, 2048, 0xfffeu);
        test_put_le16(raw, 2050, 0);
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = 15;
        p.party_y = 7;
        CHECK(csb_v1_runtime_f0267_move_original_object(&p, 5u << 10,
                  0, 0, 0, 0, 0, 1) == 1 &&
              (v < 2
               ? test_get_le16(raw, 512 + 101 * 2) == (uint16_t)(5u << 10)
               : test_get_le16(raw, 1024 + 100 * 6) == (uint16_t)(5u << 10 | 3u << 14)),
              "F0267 applies the edition chain limit and rotates each hop");
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_f0267_self_teleporter_rotated_cell(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x10u);
    test_put_le16(raw, 62, 0);
    test_put_le16(raw, 120, (uint16_t)(1u << 10));
    test_put_le16(raw, 136, (uint16_t)(3u << 10));
    test_put_le16(raw, 138, (uint16_t)(1u | (1u << 5) | (1u << 10) | (2u << 13)));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 160, (uint16_t)(5u << 10));
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (uint16_t)((DM1_EFFECT_SET << 3) | 0x40u));
    test_put_le16(raw, 166, make_sensor_target(0, 0, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    queue_square_event(&p, DM1_EVENT_TELEPORTER, DM1_EFFECT_SET, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          test_get_le16(raw, 160) == (uint16_t)((5u << 10) | (1u << 14)),
          "F0267 self teleporter rotates the object cell");
    CHECK(p.audio_runtime.totalRequests == 0 && p.timeline_queue.eventCount == 0,
          "F0267 self teleporter suppresses C001 with PartySquare true");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0249_chained_teleporter_skips_intermediate_sensor(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 2;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(0, 0)] = (uint8_t)(6u << 5);
    raw[real_format_square_offset(0, 1)] = (uint8_t)((5u << 5) | 0x10u);
    raw[real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x08u | 0x10u);
    raw[real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 2);
    test_put_le16(raw, 120, (uint16_t)(1u << 10));
    test_put_le16(raw, 122, (uint16_t)((1u << 10) | 1u));
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 136, (uint16_t)(5u << 10));
    test_put_le16(raw, 138, (uint16_t)(1u | (1u << 5) | (2u << 13)));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 142, (uint16_t)(3u << 10));
    test_put_le16(raw, 144, (uint16_t)(2u | (1u << 5) | (2u << 13)));
    test_put_le16(raw, 146, 0);
    test_put_le16(raw, 160, 0xfffeu);
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 166, make_sensor_target(0, 0, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    queue_square_event(&p, DM1_EVENT_TELEPORTER, DM1_EFFECT_SET, 0, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          test_get_le16(raw, 124) == (uint16_t)(5u << 10),
          "F0249 resolves both teleporters to the final square");
    CHECK((raw[real_format_square_offset(0, 0)] & 0x04u) == 0 &&
          p.timeline_queue.eventCount == 0,
          "F0267 does not trigger a sensor on an intermediate teleporter");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_f0249_pit_then_teleporter_skips_intermediate_sensor(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((2u << 5) | 0x10u);
    raw[9 + real_format_square_offset(0, 0)] = (uint8_t)(6u << 5);
    raw[9 + real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x08u | 0x10u);
    raw[9 + real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 76, 0);
    test_put_le16(raw, 78, 0);
    test_put_le16(raw, 80, 1);
    test_put_le16(raw, 82, 1);
    test_put_le16(raw, 84, 1);
    test_put_le16(raw, 86, 2);
    test_put_le16(raw, 120, (uint16_t)(5u << 10));
    test_put_le16(raw, 122, (uint16_t)(1u << 10));
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 136, (uint16_t)(3u << 10));
    test_put_le16(raw, 138, (uint16_t)(2u | (1u << 5) | (2u << 13)));
    test_put_le16(raw, 140, 1u << 8);
    test_put_le16(raw, 160, 0xfffeu);
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 166, make_sensor_target(0, 0, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    queue_square_event(&p, DM1_EVENT_PIT, DM1_EFFECT_SET, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          test_get_le16(raw, 124) == (uint16_t)(5u << 10),
          "F0249 resolves a pit followed by a teleporter to the final square");
    CHECK((raw[9 + real_format_square_offset(0, 0)] & 0x04u) == 0 &&
          p.timeline_queue.eventCount == 0,
          "F0267 does not trigger a sensor on a pit destination traversed in flight");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_open_pit_moves_empty_party(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)(2u << 5);
    raw[9 + real_format_square_offset(1, 1)] = (uint8_t)(1u << 5);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 1;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 0;
    queue_square_event(&p, DM1_EVENT_PIT, DM1_EFFECT_SET, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 && p.current_level == 1 &&
          p.party_x == 1 && p.party_y == 1,
          "F0249 moves the empty party across an opened pit");
    CHECK(p.audio_runtime.totalRequests == 0,
          "F0267 does not scream for an empty party");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_fakewall_empty_party_overdue(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    struct DM1_Event_V1 event;
    uint8_t raw[128];
    int event_index;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((6u << 5) | 0x04u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.game_time = 10u;
    p.current_level = 0;
    p.party_x = 1;
    p.party_y = 0;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 0;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_FAKEWALL;
    event.map_time = DM1_MAP_TIME_MAKE(0, 5u);
    event.b_mapX = 1;
    event.c_effect = DM1_EFFECT_TOGGLE;
    CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0,
          "F0242 accepts overdue toggle");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 0x04u) != 0,
          "F0242 holds an open fake wall on the empty party square");
    event_index = find_queued_event_type(&p, DM1_EVENT_FAKEWALL);
    CHECK(event_index >= 0 &&
          DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 11u &&
          p.timeline_queue.events[event_index].c_effect == DM1_EFFECT_TOGGLE,
          "F0242 retries from the original deadline and retains the toggle");
    p.party_x = 2;
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 0x04u) == 0,
          "F0242 closes after the party leaves");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_door_command_hands_off_to_animation(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 2u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = 2;
    p.party_y = 2;
    queue_square_event(&p, DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 1, 0);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 3u &&
          p.timeline_dispatch_count == 2u,
          "F0244 requeues C01 at the same deadline before F0241 steps");
    CHECK(count_queued_event_type(&p, DM1_EVENT_DOOR_ANIMATION) == 1,
          "F0241 leaves one next-step animation");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_door_empty_party_retries(void)
{
    for (int saved = 0; saved <= 1; ++saved) {
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    int event_index;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 2u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = 1;
    p.party_y = 0;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 0;
    if (saved) {
        CSB_V1_CSBWin512TimerSummary *timer = &p.csbwin_timers[0];
        p.csbwin_body_runtime_summary_valid = 1;
        p.csbwin_num_timer = 1;
        p.csbwin_timer_summary_count = 1;
        p.csbwin_timer_summary_total = 1;
        p.csbwin_max_timers = 1;
        p.csbwin_timer_queue_summary_total = 1;
        p.csbwin_timer_queue_summary_count = 1;
        p.csbwin_timer_queue[0] = 0;
        timer->valid = 1;
        timer->source_index = 0;
        timer->function = DM1_EVENT_DOOR_ANIMATION;
        timer->ubyte6 = 1;
        timer->ubyte7 = 0;
        timer->ubyte9 = DM1_EFFECT_CLEAR;
        CHECK(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 1,
              "F0241 empty-party saved timer materializes");
    } else {
        queue_square_event(&p, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_CLEAR, 1, 0);
    }
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 2u,
          "F0241 holds a partially closed door at the empty party square");
    event_index = find_queued_event_type(&p, DM1_EVENT_DOOR_ANIMATION);
    CHECK(event_index >= 0 &&
          DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 2u,
          "F0241 retries after two ticks without reopening");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 2u,
          "F0241 continues retrying while the empty party occupies the square");
    CHECK(p.audio_runtime.totalRequests == 0,
          "F0241 does not request collision sound for the empty party");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_door_saved_overdue_deadline(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    int event_index;
    CSB_V1_CSBWin512TimerSummary *timer;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 2u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.game_time = 10u;
    p.current_level = 0;
    p.party_x = 1;
    p.party_y = 0;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 0;
    timer = &p.csbwin_timers[0];
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_num_timer = 1;
    p.csbwin_timer_summary_count = 1;
    p.csbwin_timer_summary_total = 1;
    p.csbwin_max_timers = 1;
    p.csbwin_timer_queue_summary_total = 1;
    p.csbwin_timer_queue_summary_count = 1;
    p.csbwin_timer_queue[0] = 0;
    timer->time = 5u;
    timer->valid = 1;
    timer->source_index = 0;
    timer->function = DM1_EVENT_DOOR_ANIMATION;
    timer->ubyte6 = 1;
    timer->ubyte7 = 0;
    timer->ubyte9 = DM1_EFFECT_CLEAR;
    CHECK(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 1,
          "F0241 empty-party saved timer materializes");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 2u,
          "F0241 overdue empty-party timer keeps the door unchanged");
    event_index = find_queued_event_type(&p, DM1_EVENT_DOOR_ANIMATION);
    CHECK(event_index >= 0 && p.csbwin_timers[0].time == 11u &&
          DM1_MAP_TIME_TIME(p.timeline_queue.events[event_index].map_time) == 11u,
          "F0241 overdue timer catches up from its original deadline");
    CHECK(p.timeline_dispatch_count == 3u,
          "F0241 processes deadlines 5, 7 and 9 before waiting for 11");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_door_saved_rattle(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    CSB_V1_CSBWin512TimerSummary *timer;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 2u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.game_time = 0u;
    p.current_level = 0;
    p.party_x = 2;
    p.party_y = 2;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 0;
    timer = &p.csbwin_timers[0];
    p.csbwin_body_runtime_summary_valid = 1;
    p.csbwin_num_timer = 1;
    p.csbwin_timer_summary_count = 1;
    p.csbwin_timer_summary_total = 1;
    p.csbwin_max_timers = 1;
    p.csbwin_timer_queue_summary_total = 1;
    p.csbwin_timer_queue_summary_count = 1;
    p.csbwin_timer_queue[0] = 0;
    timer->time = 0u;
    timer->valid = 1;
    timer->source_index = 0;
    timer->function = DM1_EVENT_DOOR_ANIMATION;
    timer->ubyte6 = 1;
    timer->ubyte7 = 0;
    timer->ubyte9 = DM1_EFFECT_CLEAR;
    CHECK(csb_v1_runtime_materialize_csbwin_timer_queue(&p) == 1,
          "F0241 empty-party saved timer materializes");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 3u &&
          p.audio_runtime.totalRequests == 1u,
          "F0241 saved intermediate step requests door rattle");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 4u &&
          p.audio_runtime.totalRequests == 2u,
          "F0241 saved final step requests door rattle");
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          p.audio_runtime.totalRequests == 2u,
          "F0241 completed door has no further rattle");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_door_crush_reopens_on_party(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    int i;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 2u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 1;
    profile.party_y = 0;
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 2;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 12345u;
    for (i = 0; i < 2; ++i) {
        CSB_V1_Champion *c = &profile.party_state.Champions[i];
        memset(c->Slots, 0xff, sizeof(c->Slots));
        c->CurrentHealth = c->MaximumHealth = 100;
    }
    queue_square_event(&profile, DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 1, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 0u,
          "F0241 reopens a closing door on the party");
    CHECK(profile.party_state.Champions[0].CurrentHealth < 100 &&
          profile.party_state.Champions[1].CurrentHealth < 100 &&
          profile.timeline_queue.eventCount >= 1,
          "F0241 applies F0324 damage to both champions and retries");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 0u,
          "F0241 holds the reopened door for the extra source tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 1u,
          "F0241 resumes closing at source Map_Time plus two");
}

static void test_csb_door_closed_trigger_noop(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    int i;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 4u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = 1;
    profile.party_y = 0;
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 2;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 12345u;
    for (i = 0; i < 2; ++i) {
        CSB_V1_Champion *c = &profile.party_state.Champions[i];
        memset(c->Slots, 0xff, sizeof(c->Slots));
        c->CurrentHealth = c->MaximumHealth = 100;
    }
    queue_square_event(&profile, DM1_EVENT_DOOR, DM1_EFFECT_CLEAR, 1, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (raw[real_format_square_offset(1, 0)] & 7u) == 4u,
          "F0244 leaves a fully closed door unchanged");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
          profile.party_state.Champions[1].CurrentHealth == 100 &&
          profile.timeline_queue.eventCount == 0,
          "F0244 closed-door CLEAR has no collision or successor");
}

static void test_timeline_square_events_mutate_real_format_map_bytes(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_TickDispatchResult_V1 dispatch;

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        0,
        (uint8_t)(0u << 5),
        1u, /* C001_SENSOR_WALL_ORNAMENT_CLICK */
        (uint16_t)(DM1_EFFECT_SET << 3),
        make_sensor_target(1, 0, 0));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 4u);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click(
              &profile,
              0,
              0,
              1,
              -1) == 0,
          "C001 wall ornament click ignores the wrong wall cell");
    CHECK(profile.timeline_queue.eventCount == 0,
          "wrong-cell wall ornament click queues no CSB square event");
    CHECK(csb_v1_runtime_trigger_wall_ornament_click(
              &profile,
              0,
              0,
              0,
              -1) == 1,
          "C001 wall ornament click queues one remote square event");
    CHECK(profile.timeline_queue.eventCount == 1,
          "wall ornament click stores the queued remote door event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "wall ornament click remote event dispatches on the current tick");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 3u,
          "wall ornament click remote SET starts opening the target door");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 4u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;

    /* ReDMCSB TIMELINE.C F0261 dispatches C10 doors to F0244, which routes
     * into F0241 door animation; F0241 lines 754-809 steps the door-state
     * nibble and requeues until fully open/closed. */
    queue_square_event(&profile, DM1_EVENT_DOOR, DM1_EFFECT_SET, 1, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "door square event fires on the current pre-increment game time");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 3u,
          "SET door event steps a closed door state 4 -> 3");
    CHECK(profile.timeline_queue.eventCount == 1,
          "partly opened door schedules a follow-up animation event");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 2,
          "door command and animation remain visible in the dispatch result");
    CHECK(dispatch.records[0].dispatchKind == DM1_DISPATCH_SQUARE_EFFECT &&
              dispatch.records[0].eventType == DM1_EVENT_DOOR &&
              dispatch.records[1].eventType == DM1_EVENT_DOOR_ANIMATION,
          "door square event hands off to the C01 animation boundary");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first follow-up door animation tick fires");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 2u,
          "door animation follow-up steps state 3 -> 2");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second follow-up door animation tick fires");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 1u,
          "door animation follow-up steps state 2 -> 1");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "third follow-up door animation tick fires");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 0u,
          "door animation follow-up reaches fully open state 0");
    CHECK(profile.timeline_queue.eventCount == 0,
          "fully opened door leaves no pending door-animation event");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(0, 1)] = (uint8_t)(6u << 5);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_event(&profile, DM1_EVENT_FAKEWALL, DM1_EFFECT_SET, 0, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "fakewall square event fires on the current tick");
    CHECK((raw[real_format_square_offset(0, 1)] & 0x04u) == 0x04u,
          "fakewall SET toggles the open/active square flag");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x08u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_event(&profile, DM1_EVENT_TELEPORTER, DM1_EFFECT_TOGGLE, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "teleporter square event fires on the current tick");
    CHECK((raw[real_format_square_offset(1, 1)] & 0x08u) == 0u,
          "teleporter TOGGLE clears an already-open square flag");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(2, 1)] = (uint8_t)(2u << 5);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_event(&profile, DM1_EVENT_PIT, DM1_EFFECT_TOGGLE, 2, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "pit square event fires on the current tick");
    CHECK((raw[real_format_square_offset(2, 1)] & 0x08u) == 0x08u,
          "pit TOGGLE sets a closed square's open flag");
}

static void make_real_format_sensor_dungeon(CSB_V1_DungeonData *dungeon,
                                            uint8_t *raw,
                                            size_t raw_size,
                                            int sensor_x,
                                            int sensor_y,
                                            uint8_t sensor_square,
                                            uint16_t sensor_type_data,
                                            uint16_t sensor_flags,
                                            uint16_t sensor_target)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 1;

    raw[real_format_square_offset(sensor_x, sensor_y)] =
        (uint8_t)(sensor_square | 0x10u);
    test_put_le16(raw, 60 + sensor_x * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, sensor_type_data);
    test_put_le16(raw, 72, sensor_flags);
    test_put_le16(raw, 74, sensor_target);
}

static uint16_t make_sensor_target(int x, int y, int cell)
{
    return (uint16_t)(((cell & 3) << 4) |
                      ((x & 0x1f) << 6) |
                      ((y & 0x1f) << 11));
}

static void make_real_format_c013_storage_rotation_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 5;
    dungeon->thing_data_bases[5] = 108;
    dungeon->thing_type_counts[5] = 1;

    raw[real_format_square_offset(0, 0)] = 0x10u; /* wall + thing list */
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5); /* fake wall */
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(3u << 10)); /* C013 sensor 0 */
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 4u));
    test_put_le16(raw, 70,
                  (uint16_t)((32u << 7) |
                             DM1_SENSOR_WALL_SINGLE_OBJECT_STORAGE_ROTATE));
    test_put_le16(raw, 72, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 74, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 100, (uint16_t)(5u << 10)); /* C013 sensor 1 -> object */
    /* The rotated companion listens for Type 51, so a Type 32 pickup does
     * not deposit the hand object again during the same source-ordered pass. */
    test_put_le16(raw, 102,
                  (uint16_t)((51u << 7) |
                             DM1_SENSOR_WALL_SINGLE_OBJECT_STORAGE_ROTATE));
    test_put_le16(raw, 104, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 106, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 108, 0xfffeu);
    test_put_le16(raw, 110, 8u); /* weapon/object type used by C013 data */
}

static void make_real_format_c011_rotation_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 5;
    dungeon->thing_data_bases[5] = 108;
    dungeon->thing_type_counts[5] = 1;

    raw[real_format_square_offset(0, 0)] = 0x10u;
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 4u));
    test_put_le16(raw, 70,
                  (uint16_t)((32u << 7) |
                             0u));
    test_put_le16(raw, 72, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 74, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 100, 0xfffeu);
    test_put_le16(raw, 102,
                  (uint16_t)((32u << 7) |
                             DM1_SENSOR_WALL_CLICK_OBJ_REMOVED_ROTATE));
    test_put_le16(raw, 104, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 106, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 108, 0xfffeu);
    test_put_le16(raw, 110, 8u);
}

static void make_real_format_c012_generator_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 1;
    dungeon->thing_data_bases[5] = 76;
    dungeon->thing_type_counts[5] = 1;

    raw[real_format_square_offset(0, 0)] = 0x10u;
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70,
                  (uint16_t)((51u << 7) |
                             DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE));
    test_put_le16(raw, 72, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 74, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 76, 0xffffu);
    test_put_le16(raw, 78, 0u);
}

static void make_real_format_c016_exchange_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 1;
    dungeon->thing_data_bases[5] = 76;
    dungeon->thing_type_counts[5] = 2;

    raw[real_format_square_offset(0, 0)] = 0x10u;
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 68, (uint16_t)(5u << 10));
    test_put_le16(raw, 70,
                  (uint16_t)((32u << 7) |
                             DM1_SENSOR_WALL_OBJECT_EXCHANGER));
    test_put_le16(raw, 72, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 74, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78, 12u);
    test_put_le16(raw, 80, 0xfffeu);
    test_put_le16(raw, 82, 8u);
}

static void make_real_format_c017_remove_sensor_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[3] = 68;
    dungeon->thing_type_counts[3] = 5;
    dungeon->thing_data_bases[5] = 108;
    dungeon->thing_type_counts[5] = 1;

    raw[real_format_square_offset(0, 0)] = 0x10u;
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    test_put_le16(raw, 60, 0);
    /* The C001 peer is in cell 1; M011_CELL is bits 14-15, not the low
     * object-index bits. The clicked C017 remains in cell 0. */
    test_put_le16(raw, 66,
                  (uint16_t)((3u << 10) | 1u | (1u << 14)));
    test_put_le16(raw, 76, (uint16_t)((3u << 10) | 4u));
    test_put_le16(raw, 78,
                  (uint16_t)((32u << 7) |
                             DM1_SENSOR_WALL_ORNAMENT_CLICK));
    test_put_le16(raw, 80, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 82, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 100, 0xfffeu);
    test_put_le16(raw, 102,
                  (uint16_t)((32u << 7) |
                             DM1_SENSOR_WALL_CLICK_OBJ_REMOVED_REMOVE_SENSOR));
    test_put_le16(raw, 104, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 106, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 108, 0xfffeu);
    test_put_le16(raw, 110, 8u);
}

static void make_real_format_wall_text_dungeon(CSB_V1_DungeonData *dungeon,
                                               uint8_t *raw,
                                               size_t raw_size,
                                               int text_cell,
                                               uint16_t text_word)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[2] = 68;
    dungeon->thing_type_counts[2] = 1;

    raw[real_format_square_offset(0, 0)] = (uint8_t)((0u << 5) | 0x10u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 66,
                  (uint16_t)(((text_cell & 3) << 14) | (2u << 10)));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, text_word);
}

static void make_real_format_corridor_text_generator_dungeon(
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    memset(dungeon, 0, sizeof(*dungeon));
    memset(raw, 0, raw_size);
    dungeon->level_count = 1;
    dungeon->level_widths[0] = 3;
    dungeon->level_heights[0] = 3;
    dungeon->level_offsets[0] = 0;
    dungeon->square_bytes = 1;
    dungeon->raw_data = raw;
    dungeon->raw_size = (int)raw_size;
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[2] = 70;
    dungeon->thing_type_counts[2] = 1;
    dungeon->thing_data_bases[3] = 74;
    dungeon->thing_type_counts[3] = 1;
    dungeon->thing_data_bases[4] = 82;
    dungeon->thing_type_counts[4] = 1;

    raw[real_format_square_offset(1, 0)] = (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(2u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, (uint16_t)(3u << 10));
    test_put_le16(raw, 72, 0x0000u);
    test_put_le16(raw, 74, 0xfffeu);
    test_put_le16(raw, 76, (uint16_t)((9u << 7) | 6u));
    test_put_le16(raw, 78, (uint16_t)((1u << 7) | (1u << 6)));
    /* DEFS.H SENSOR.Local.Multiple = (Ticks3 << 4) | HealthMultiplier5;
     * store the full field in bits15:4 and leave reserved low4 nonzero. */
    test_put_le16(raw, 80, (uint16_t)((((3u << 4) | 5u) << 4) | 0xbu));
    test_put_le16(raw, 82, 0xffffu);
}

/* TIMELINE.C F0245 resolves count and direction before GROUP.C F0185
 * checks active capacity and allocates a group. M045=0 uses map difficulty. */
/* GROUP.C F0185 requests BUZZ after successful placement, and
 * TIMELINE.C F0245 requests another when the sensor is Audible. */
static void test_csb_f0185_generator_buzz(void)
{
    for (int audible = 0; audible <= 1; ++audible) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint8_t raw[192];
        make_real_format_corridor_text_generator_dungeon(&d, raw, sizeof(raw));
        csb_v1_runtime_init(&p, NULL);
        p.chaos_magic.magic_initialized = 1;
        p.dungeon_handle = &d;
        p.current_level = 0;
        p.party_x = 1;
        p.party_y = 1;
        p.variant_id = CSB_V1_VARIANT_ST21_EN;
        test_put_le16(raw, 78, (uint16_t)((1u << 7) | (audible << 6)));
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_SET, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1, "F0185 generator dispatches");
        CHECK(p.audio_runtime.totalRequests == (unsigned)(1 + audible) &&
              p.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_BUZZ,
              "F0185 buzz is independent of the F0245 audible buzz");
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0245_generator_shared_stream(void)
{
    for (int scenario = 0; scenario < 4; ++scenario) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint8_t raw[192];
        uint32_t expected = 123u;
        int direction = 0, jitter = 0;
        const struct CreatureBehaviorProfile_Compat *creature =
            CREATURE_GetProfile_Compat(9);
        make_real_format_corridor_text_generator_dungeon(&d, raw, sizeof(raw));
        d.map_difficulty[0] = 7;
        csb_v1_runtime_init(&p, NULL);
        p.chaos_magic.magic_initialized = 1;
        p.dungeon_handle = &d;
        p.current_level = 0;
        p.party_x = 2;
        p.party_y = 2;
        p.variant_id = scenario == 3 ? CSB_V1_VARIANT_AMIGA35_EN : CSB_V1_VARIANT_ST21_EN;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = expected;
        test_put_le16(raw, 80, 0); /* source map difficulty fallback */
        if (scenario < 2) {
            /* random count, followed by direction even if F0185 fails */
            test_put_le16(raw, 78, (uint16_t)(11u << 7));
            (void)test_source_random(&expected, 3);
            (void)test_source_random(&expected, 4);
        } else {
            direction = test_source_random(&expected, 4);
            jitter = test_source_random(&expected, (creature->baseHealth >> 2) + 1);
            (void)direction;
            if (scenario == 2 || scenario == 3) {
                struct DM1ActiveGroup_Compat active;
                struct DungeonGroup_Compat group;
                struct DM1CreatureInfo_Compat info;
                struct RngState_Compat rng;
                DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
                memset(&active, 0, sizeof(active));
                memset(&group, 0, sizeof(group));
                group.creatureType = 9;
                group.count = 0;
                rng.seed = expected;
                CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(9, &info) &&
                          F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                              &active, &group, &info, -1, 0, p.game_time,
                              &rng, &aspect),
                      "F0185 source aspect oracle succeeds");
                expected = rng.seed;
            }
        }
        if (scenario == 0) d.thing_type_counts[4] = 0;
        if (scenario == 1 || scenario == 3) {
            p.active_group_state_count = 55;
            for (int i = 0; i < 55; ++i) {
                p.active_group_state[i].valid = 1;
                p.active_group_state[i].map_index = 0;
                p.active_group_state[i].group_thing = (uint16_t)((4u << 10) | (i + 1));
            }
        }
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_SET, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1, "F0245 generator event dispatches");
        if (scenario < 2) {
            CHECK(p.csbwin_random_seed == expected && test_get_le16(raw, 66) == (2u << 10),
                  "F0245 consumes count and direction before failed allocation or capacity");
        } else {
            CHECK(p.csbwin_random_seed == expected &&
                  test_get_le16(raw, 88) == creature->baseHealth * 7 + jitter &&
                  test_get_le16(raw, 66) == (4u << 10),
                  "F0185 uses shared RNG, map difficulty and edition capacity");
        }
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0245_party_text_message(void)
{
    static const int variants[] = {CSB_V1_VARIANT_ST20_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        CSB_V1_RuntimePartyTextRowsReceipt saved;
        make_real_format_corridor_text_generator_dungeon(&dungeon, raw, sizeof(raw));
        test_put_le16(raw, 70, 0xfffeu);
        dungeon.text_data_base = 110;
        dungeon.text_word_count = 3;
        test_put_le16(raw, 110, (12u << 10) | 6u);
        test_put_le16(raw, 112, (8u << 10) | (2u << 5) | 12u);
        test_put_le16(raw, 114, (15u << 5) | 31u);
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[v];
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = 1;
        p.party_y = 0;
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_SET, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              p.csb_party_text_rows_receipt.valid &&
              strcmp(p.csb_party_text_rows_receipt.rows[3], "MAGICMAP") == 0 &&
              p.csb_party_text_row_colors[3] == 15,
              "F0245 newly visible party-square text prints white");
        saved = p.csb_party_text_rows_receipt;
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_SET, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              memcmp(&saved, &p.csb_party_text_rows_receipt, sizeof(saved)) == 0,
              "F0245 already visible text does not print again");
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_CLEAR, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1, "F0245 hides text");
        p.party_x = 2;
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_TOGGLE, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              memcmp(&saved, &p.csb_party_text_rows_receipt, sizeof(saved)) == 0,
              "F0245 off-party visibility does not print");
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_CLEAR, 1, 0);
        (void)csb_v1_runtime_tick_v1(&p);
        p.party_x = 1;
        queue_square_event(&p, DM1_EVENT_CORRIDOR, DM1_EFFECT_TOGGLE, 1, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              strcmp(p.csb_party_text_rows_receipt.rows[2], "MAGICMAP") == 0 &&
              strcmp(p.csb_party_text_rows_receipt.rows[3], "MAGICMAP") == 0,
              "F0245 toggle prints a second scrolling row");
        memset(&p.csb_party_text_rows_receipt, 0, sizeof(p.csb_party_text_rows_receipt));
        memset(&p.csbwin_text_message_receipt, 0, sizeof(p.csbwin_text_message_receipt));
        test_put_le16(raw, 72, 0);
        raw[real_format_square_offset(1, 0)] = 0x10u;
        queue_square_cell_event(&p, DM1_EVENT_WALL, DM1_EFFECT_SET, 1, 0, 0);
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 && (raw[72] & 1u) &&
              !p.csb_party_text_rows_receipt.valid && !p.csbwin_text_message_receipt.valid,
              "F0248 wall visibility changes without printing");
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_timeline_corridor_text_and_generator_mutations(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct DM1_TickDispatchResult_V1 dispatch;
    uint16_t text_word;
    uint16_t type_data;
    uint16_t group_flags;
    uint32_t c37_delay_ticks;
    int c33_event_index;
    int c38_event_index;
    int expected_c38_damage;
    int expected_c38_wounds;
    int expected_c38_poison;
    uint32_t c38_time_offset;
    int found_c38_window;
    int followup_damage_ch0;
    int followup_damage_ch1;
    uint32_t c38_audio_requests_before;
    struct RngState_Compat generationRng;
    int expectedGenerationHealth[4], generationHealthCalls;
    int i;

    make_real_format_corridor_text_generator_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 2;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 2;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 20;
    profile.party_state.Champions[0].MaximumHealth = 20;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 2;
    profile.party_state.Champions[1].CurrentHealth = 200;
    profile.party_state.Champions[1].MaximumHealth = 200;
    profile.party_state.Champions[1].Attributes = 0;
    profile.party_state.Champions[1].Cell = 0;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    profile.party_state.Champions[1].Skills[7] = 8;

    /* The shared F0230/F0736 resolver carries the source F0308 luck step
     * (ReDMCSB PROJEXPL.C:1353-1371), so any fixed C38 dispatch seed has a
     * bounded champion-escape probability.  Search a timeline offset where
     * the deterministic golem attack (a) lands with a wound mask on the
     * cell-ordered target at the C38 dispatch time, and (b) lands lethal
     * hits at the two manual follow-up dispatches two and three ticks
     * later, matching the seed-search pattern of the poison C38 fixture
     * below.  The scenario only uses relative event times, so shifting the
     * initial game time preserves every intermediate assertion. */
    c38_time_offset = 0;
    found_c38_window = 0;
    for (i = 0; i < 4096; ++i) {
        expected_c38_damage = expected_c38_shared_combat_damage(
            &profile.party_state.Champions[1],
            1,
            16u + (uint32_t)i,
            1,
            1,
            9,
            0,
            &expected_c38_wounds,
            &expected_c38_poison);
        if (expected_c38_damage <= 0 ||
            expected_c38_wounds == 0 ||
            expected_c38_poison != 0) {
            continue;
        }
        followup_damage_ch0 = expected_c38_shared_combat_damage(
            &profile.party_state.Champions[0],
            0,
            19u + (uint32_t)i,
            1,
            1,
            9,
            0,
            NULL,
            NULL);
        if (followup_damage_ch0 < 2) continue;
        followup_damage_ch1 = expected_c38_shared_combat_damage(
            &profile.party_state.Champions[1],
            1,
            20u + (uint32_t)i,
            1,
            1,
            9,
            0,
            NULL,
            NULL);
        if (followup_damage_ch1 < 2) continue;
        c38_time_offset = (uint32_t)i;
        found_c38_window = 1;
        break;
    }
    CHECK(found_c38_window,
          "C38 fixture finds a deterministic hit/lethal seed window");
    profile.game_time = c38_time_offset;
    profile.timeline_queue.gameTick = c38_time_offset;
    /* F0185 consumes one direction draw before single-creature health.
     * The fixture source field is HealthMultiplier5, not reserved low4=11. */
    F0730_COMBAT_RngInit_Compat(&generationRng,
        profile.csbwin_random_seed);
    (void)F0732_COMBAT_RngRandom_Compat(&generationRng, 4);
    CHECK(F0862_RUNTIME_ComputeSpawnedGroupHealth_Compat(
              9, 5, 0, &generationRng, expectedGenerationHealth,
              &generationHealthCalls) == 1,
          "C006 expected health uses the source multiplier field");

    {
        struct DM1ActiveGroup_Compat active;
        struct DungeonGroup_Compat group;
        struct DM1CreatureInfo_Compat info;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        memset(&active, 0, sizeof(active));
        memset(&group, 0, sizeof(group));
        group.creatureType = 9;
        CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(9, &info) &&
                  F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                      &active, &group, &info, -1, 0, profile.game_time,
                      &generationRng, &aspect),
              "F0185 placement initializes the generated group's source aspect");
    }

    queue_square_event(
        &profile,
        DM1_EVENT_CORRIDOR,
        DM1_EFFECT_SET,
        1,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C05 corridor event fires on the current tick");
    text_word = (uint16_t)(raw[72] | ((uint16_t)raw[73] << 8));
    CHECK((text_word & 0x0001u) == 0x0001u,
          "C05 corridor SET marks textstring visible");
    type_data = (uint16_t)(raw[76] | ((uint16_t)raw[77] << 8));
    CHECK((type_data & 0x007fu) == 0u && (type_data >> 7) == 9u,
          "C05 C006 generator disables sensor while preserving creature data");
    CHECK((uint16_t)(raw[66] | ((uint16_t)raw[67] << 8)) == (uint16_t)(4u << 10),
          "C05 C006 generator links the materialized group at the square head");
    CHECK((uint16_t)(raw[82] | ((uint16_t)raw[83] << 8)) == (uint16_t)(2u << 10),
          "materialized group preserves the previous textstring chain as Next");
    CHECK(profile.csbwin_random_seed == generationRng.seed,
          "generated group consumes F0183/F0179 draws after health");
    CHECK(raw[86] == 9u,
          "materialized group writes creature type from sensor data");
    CHECK(raw[87] == 0xffu,
          "single generated creature uses the source centered group cell marker");
    CHECK((uint16_t)(raw[88] | ((uint16_t)raw[89] << 8)) ==
              (uint16_t)expectedGenerationHealth[0],
          "materialized group uses high12 Multiple health5 and ignores reserved low4");
    group_flags = (uint16_t)(raw[96] | ((uint16_t)raw[97] << 8));
    CHECK(((group_flags >> 5) & 0x03u) == 0u,
          "materialized single-creature group stores source 0-based count");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].group_thing ==
                  (uint16_t)(4u << 10) &&
              profile.active_group_state[0].map_x == 1 &&
              profile.active_group_state[0].map_y == 0 &&
              profile.active_group_state[0].home_map_x == 1 &&
              profile.active_group_state[0].home_map_y == 0 &&
              profile.active_group_state[0].cells == raw[87] &&
              (profile.active_group_state[0].directions & 0x0003u) ==
                  ((group_flags >> 8) & 0x03u),
          "C05 generator initializes native active-group cells/directions/home state");
    /* Face the generated mummy south so ReDMCSB F0200 can see the party two
     * squares south; F0209 must not infer sight from alignment alone. */
    group_flags = (uint16_t)((test_get_le16(raw, 96) & ~0x0300u) | (2u << 8));
    test_put_le16(raw, 96, group_flags);
    profile.active_group_state[0].directions = 2u;
    CHECK(profile.timeline_queue.eventCount == 2,
          "C05 C006 generator schedules C37 wander plus delayed C65 re-enable");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first post-generator tick dispatches the generated group's C37 event");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1 &&
              dispatch.count == 1 &&
              dispatch.records[0].eventType == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
              dispatch.records[0].dispatchKind == DM1_DISPATCH_CREATURE_AI &&
              dispatch.records[0].mapX == 1 &&
              dispatch.records[0].mapY == 0,
          "generated group C37 dispatch keeps source square and creature-AI kind");
    CHECK(dispatch.records[0].aux0 == (255 - 21),
          "generated group C37 priority follows 255 - creature movement ticks");
    group_flags = (uint16_t)(raw[96] | ((uint16_t)raw[97] << 8));
    CHECK((group_flags & 0x000fu) == 7u,
          "generated group C37 mutates visible wander behavior to approach");
    CHECK(((group_flags >> 8) & 0x03u) == 2u &&
              (profile.active_group_state[0].directions & 0x0003u) == 2u,
          "generated group C37 preserves its existing facing during the approach transition");
    CHECK(profile.timeline_queue.eventCount == 2,
          "C37 approach behavior queues the next group behavior tick beside C65");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second post-generator tick dispatches the queued approach C37");
    CHECK((uint16_t)(raw[66] | ((uint16_t)raw[67] << 8)) == (uint16_t)(2u << 10),
          "approach C37 unlinks the group from the source corridor square");
    CHECK((uint16_t)(raw[68] | ((uint16_t)raw[69] << 8)) == (uint16_t)(4u << 10),
          "approach C37 links the group at the next square toward the party");
    CHECK((uint16_t)(raw[82] | ((uint16_t)raw[83] << 8)) == 0xfffeu,
          "moved group preserves the destination's previous thing chain");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].map_x == 1 &&
              profile.active_group_state[0].map_y == 1 &&
              profile.active_group_state[0].prior_map_x == 1 &&
              profile.active_group_state[0].prior_map_y == 0 &&
              profile.active_group_state[0].home_map_x == 1 &&
              profile.active_group_state[0].home_map_y == 0 &&
              (profile.active_group_state[0].directions & 0x0003u) == 2u &&
              profile.active_group_state[0].last_move_time <= profile.game_time,
          "C37 approach updates native active-group current/prior state");
    c38_event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    c37_delay_ticks = c38_event_index >= 0
        ? DM1_MAP_TIME_TIME(
              profile.timeline_queue.events[c38_event_index].map_time) -
              profile.game_time
        : 0u;
    CHECK(c38_event_index >= 0 &&
              c37_delay_ticks >= 9u && c37_delay_ticks <= 12u,
          "visible C7 pursuit uses half MovementTicks plus the source C37 delay draw");
    CHECK(profile.timeline_queue.eventCount == 2,
          "C65 and the future approach C37 remain queued after movement");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "third post-generator tick reaches the delayed C65 boundary");
    type_data = (uint16_t)(raw[76] | ((uint16_t)raw[77] << 8));
    CHECK((type_data & 0x007fu) == 6u && (type_data >> 7) == 9u,
          "delayed C65 re-enables the generator sensor and preserves data");
    CHECK(profile.timeline_queue.eventCount == 1,
          "delayed C65 consumes itself while the future C37 remains queued");
    for (i = 0;
         i < 32 &&
             count_queued_event_type(
                 &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 0;
         ++i) {
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "advance to the source-timed adjacent approach C37 boundary");
    }
    group_flags = (uint16_t)(raw[96] | ((uint16_t)raw[97] << 8));
    CHECK((group_flags & 0x000fu) == 6u,
          "adjacent C7 approach C37 mutates the generated group to attack");
    CHECK(((group_flags >> 8) & 0x03u) == 2u &&
              (profile.active_group_state[0].directions & 0x0003u) == 2u,
          "adjacent C7 attack transition preserves source-facing direction state");
    CHECK((uint16_t)(raw[68] | ((uint16_t)raw[69] << 8)) == (uint16_t)(4u << 10),
          "adjacent attack transition does not move the group onto the party square");
    CHECK(profile.timeline_queue.eventCount == 1,
          "adjacent attack transition queues one C38 creature attack event");
    /* Search the source combat stream after the four group prelude draws. */
    {
        uint32_t initial_seed = profile.csbwin_random_seed;
        for (i = 0; i < 65536; ++i) {
            uint32_t attack_seed = initial_seed + (uint32_t)i;
            for (int draw = 0; draw < 4; ++draw)
                (void)test_source_random(&attack_seed, 65536);
            expected_c38_damage = expected_c38_native_combat_damage(
                &profile.party_state.Champions[1], 1, attack_seed,
                1, 1, 9, 0, &expected_c38_wounds,
                &expected_c38_poison, NULL, 0, 0, 0);
            if (expected_c38_damage > 0 && expected_c38_wounds) break;
        }
        profile.csbwin_random_seed = initial_seed + (uint32_t)i;
    }
    c38_audio_requests_before = profile.audio_runtime.totalRequests;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "next tick dispatches the bounded C38 attack event");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1 &&
              dispatch.count == 1 &&
              dispatch.records[0].eventType == DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
              dispatch.records[0].dispatchKind == DM1_DISPATCH_CREATURE_AI &&
              dispatch.records[0].mapX == 1 &&
              dispatch.records[0].mapY == 1,
          "bounded C38 attack event keeps the adjacent group square");
    CHECK(dispatch.records[0].aux0 == (255 - 21),
          "bounded C38 attack event priority follows 255 - creature movement ticks");
    CHECK(expected_c38_damage > 0 &&
              profile.party_state.Champions[0].CurrentHealth == 20 &&
              profile.party_state.Champions[1].CurrentHealth ==
                  200 - expected_c38_damage,
          "bounded C38 attack event uses shared combat damage with imported PARRY level");
    CHECK(profile.party_state.Champions[1].Wounds ==
              (uint16_t)expected_c38_wounds,
          "F0230 applies the native F0321 wound mask");
    CHECK(expected_c38_poison == 0 &&
              profile.party_state.Champions[1].PoisonEventCount == 0,
          "bounded non-poison C38 attack leaves poison state clear");
    CHECK(profile.active_group_state_count == 1u &&
              (profile.active_group_state[0].aspect[0] & 0x80u) != 0u,
          "bounded C38 attack sets native active-group attack aspect bit");
    CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex ==
              CSB_V1_SOUND_WOODEN_THUD_ATTACK_TROLIN_ANTMAN_STONE_GOLEM &&
              profile.audio_runtime.totalRequests ==
                  c38_audio_requests_before + 1u,
          "bounded C38 attack requests source-mapped prioritized attack sound");
    CHECK(profile.timeline_queue.eventCount == 2 &&
              find_queued_event_type(&profile, DM1_EVENT_HIDE_DAMAGE_RECEIVED) >= 0,
          "bounded C38 attack queues F0208 continuation and F0320's C12");
    c33_event_index =
        find_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
    c38_event_index =
        find_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    CHECK((c33_event_index >= 0) != (c38_event_index >= 0),
          "F0208 queues the earlier C33 or C38 boundary, never both");
    if (c33_event_index >= 0) {
        const struct DM1_Event_V1 *event =
            &profile.timeline_queue.events[c33_event_index];
        CHECK(DM1_MAP_TIME_TIME(event->map_time) > profile.game_time &&
                  event->priority == (uint8_t)(255 - 21) &&
                  event->c_effect > 0,
              "C33 stores the remaining behavior delay and source priority");
    } else if (c38_event_index >= 0) {
        const struct DM1_Event_V1 *event =
            &profile.timeline_queue.events[c38_event_index];
        /* F0208 selects C38 when the behavior deadline is equal to
         * the aspect deadline. This source seed yields equal deadlines. */
        CHECK(DM1_MAP_TIME_TIME(event->map_time) > profile.game_time &&
                  event->priority == (uint8_t)(255 - 21) &&
                  event->c_effect == 0,
              "C38 preserves the coincident source aspect deadline");
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "next tick advances the source-timed C38 continuation");
    CHECK(profile.audio_runtime.lastPlayedSoundIndex ==
              CSB_V1_SOUND_WOODEN_THUD_ATTACK_TROLIN_ANTMAN_STONE_GOLEM &&
              profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE,
          "next tick flushes pending C38 attack sound before continuation");
    for (i = 0; i < 64 &&
                (profile.active_group_state[0].aspect[0] & 0x80u) != 0u;
         ++i) {
        if (csb_v1_runtime_tick_v1(&profile) != 1) break;
    }
    CHECK((profile.active_group_state[0].aspect[0] & 0x80u) == 0u,
          "F0179 clears attack presentation when the source animation ends");
    CHECK(profile.timeline_queue.eventCount > 0,
          "C33/C38 continuation remains scheduled after the attack animation");
    {
        const unsigned short champion0_health =
            profile.party_state.Champions[0].CurrentHealth;
        const unsigned short champion1_health =
            profile.party_state.Champions[1].CurrentHealth;
        const uint32_t requests_before = profile.audio_runtime.totalRequests;

        /* The queued group remains at (1,1), but the party has moved away
         * before this C38 dispatch. F0286 must report no target, even though
         * the runtime still contains living champions. */
        profile.active_group_state[0].target_map_x = 1;
        profile.active_group_state[0].target_map_y = 1;
        profile.party_x = 20;
        profile.party_y = 20;
        queue_square_event(
            &profile,
            DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
            DM1_EFFECT_SET,
            1,
            1);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C38 with no champion in the current attack cells dispatches");
        CHECK(profile.party_state.Champions[0].CurrentHealth ==
                  champion0_health &&
                  profile.party_state.Champions[1].CurrentHealth ==
                  champion1_health,
              "C38 with no current target does not damage an arbitrary living champion");
        CHECK(profile.audio_runtime.totalRequests == requests_before &&
                  (profile.active_group_state[0].aspect[0] & 0x80u) == 0u,
              "C38 with no current target emits no attack presentation");
        profile.party_x = 1;
        profile.party_y = 2;
    }
    profile.party_state.Champions[0].Cell = 0;
    profile.party_state.Champions[1].Cell = 2;
    profile.active_group_state[0].directions =
        (uint16_t)((profile.active_group_state[0].directions & ~0x0003u) |
                   0x0002u);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xFFF0u) | 6u));
    profile.party_state.Champions[0].CurrentHealth = 2;
    profile.party_state.Champions[1].CurrentHealth = 200;
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    for (i = 0; i < 64 && profile.party_state.Champions[0].CurrentHealth; ++i)
        if (csb_v1_runtime_tick_v1(&profile) != 1) break;
    CHECK(profile.party_state.Champions[0].CurrentHealth == 0 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u),
          "bounded lethal C38 marks the damaged champion dead");
    CHECK(profile.party_state.LeaderIndex == 1 && profile.leader_index == 1,
          "bounded lethal C38 moves leadership to the next living champion");
    CHECK(profile.party_state.Champions[1].CurrentHealth > 0,
          "bounded lethal C38 leaves the next champion alive");
    profile.party_state.Champions[1].CurrentHealth = 2;
    for (i = 0; i < 64 && profile.game_over == 0; ++i) {
        if (csb_v1_runtime_tick_v1(&profile) != 1) break;
    }
    CHECK(profile.game_over == 1,
          "bounded C38 cadence reaches the final knockout after C33 continuation");
    CHECK(profile.party_state.Champions[1].CurrentHealth == 0 &&
              (profile.party_state.Champions[1].Attributes & 0x1000u),
          "bounded final C38 marks the last living champion dead");
    CHECK(profile.party_state.LeaderIndex == 1 && profile.leader_index == 1 &&
              profile.game_over == 1,
          "bounded final C38 retains source leadership and marks CSB runtime game over");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 0,
          "game-over CSB runtime blocks further V1 ticks after final knockout");
}

static void test_c37_group_approach_without_champions(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 ev;
    int event_index;

    printf("\n-- CSB C37 group movement into empty square thing-list --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0u);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 78, 0u);
    test_put_le16(raw, 80, 0u);
    test_put_le16(raw, 82, 0u);
    test_put_le16(raw, 84, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 0;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 0;
    profile.party_state.LeaderIndex = -1;
    profile.leader_index = -1;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 empty-destination fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 empty-destination fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == 0xfffeu,
          "C37 empty-destination move unlinks the source square");
    CHECK((raw[real_format_square_offset(0, 1)] & 0x10u) == 0x10u,
          "C37 empty-destination move marks the target square thing-list flag");
    CHECK(test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C37 empty-destination move inserts the group into the reserved slot");
    CHECK(test_get_le16(raw, 70) == 0xfffeu,
          "C37 empty-destination move terminates the moved group chain");
    CHECK(test_get_le16(raw, 60 + 1 * 2) == 2u &&
              test_get_le16(raw, 60 + 2 * 2) == 2u,
          "C37 empty-destination move increments later column first-thing counts");
    CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex ==
              CSB_V1_SOUND_MOVE_MUMMY_TROLIN_ANTMAN_STONE_GOLEM_GIGGLER_VEXIRK_DEMON &&
              profile.audio_runtime.totalRequests == 1u,
          "C37 empty-destination move requests source-mapped movement sound");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].group_thing ==
                  (uint16_t)(4u << 10) &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 1 &&
              profile.active_group_state[0].prior_map_x == 0 &&
              profile.active_group_state[0].prior_map_y == 0 &&
              profile.active_group_state[0].home_map_x == 0 &&
              profile.active_group_state[0].home_map_y == 0 &&
              ((profile.active_group_state[0].directions & 0x0003u) == 2u),
          "C37 empty-destination move retains the party-facing group direction");
    event_index = find_queued_group_boundary(&profile);
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].b_mapX == 0 &&
              profile.timeline_queue.events[event_index].b_mapY == 1,
          "C37 empty-destination move requeues behavior from the created target list");
}

/* ReDMCSB GROUP.C F0209:2006-2033: C31 is not an ordinary C37 update.  A
 * party bump deletes obsolete group work and immediately enters C6 attack. */
/* F0366 invokes F0209 with a negative C31 creation request. */
static void test_c37_group_approach_creates_empty_destination_thing_list(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 ev;
    int event_index;

    printf("\n-- CSB C37 group movement into empty square thing-list --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0u);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 78, 0u);
    test_put_le16(raw, 80, 0u);
    test_put_le16(raw, 82, 0u);
    test_put_le16(raw, 84, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 empty-destination fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 empty-destination fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == 0xfffeu,
          "C37 empty-destination move unlinks the source square");
    CHECK((raw[real_format_square_offset(0, 1)] & 0x10u) == 0x10u,
          "C37 empty-destination move marks the target square thing-list flag");
    CHECK(test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C37 empty-destination move inserts the group into the reserved slot");
    CHECK(test_get_le16(raw, 70) == 0xfffeu,
          "C37 empty-destination move terminates the moved group chain");
    CHECK(test_get_le16(raw, 60 + 1 * 2) == 2u &&
              test_get_le16(raw, 60 + 2 * 2) == 2u,
          "C37 empty-destination move increments later column first-thing counts");
    CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex ==
              CSB_V1_SOUND_MOVE_MUMMY_TROLIN_ANTMAN_STONE_GOLEM_GIGGLER_VEXIRK_DEMON &&
              profile.audio_runtime.totalRequests == 1u,
          "C37 empty-destination move requests source-mapped movement sound");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].group_thing ==
                  (uint16_t)(4u << 10) &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 1 &&
              profile.active_group_state[0].prior_map_x == 0 &&
              profile.active_group_state[0].prior_map_y == 0 &&
              profile.active_group_state[0].home_map_x == 0 &&
              profile.active_group_state[0].home_map_y == 0 &&
              ((profile.active_group_state[0].directions & 0x0003u) == 2u),
          "C37 empty-destination move retains the party-facing group direction");
    event_index = find_queued_group_boundary(&profile);
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].b_mapX == 0 &&
              profile.timeline_queue.events[event_index].b_mapY == 1,
          "C37 empty-destination move requeues behavior from the created target list");
}

/* ReDMCSB GROUP.C F0209:2006-2033: C31 is not an ordinary C37 update.  A
 * party bump deletes obsolete group work and immediately enters C6 attack. */
/* F0366 invokes F0209 with a negative C31 creation request. */
static void test_csb_bump_freeze_creation(void)
{
    int scenario;
    for (scenario = 0; scenario < 3; ++scenario) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        CSB_V1_PartyState party;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        CSB_V1_InputCommandRuntimeResult result;
        uint8_t raw[144];
        int next;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[4] = 70;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(1, 1)] = (1u << 5) | 0x10u;
        raw[real_format_square_offset(1, 2)] = 1u << 5;
        test_put_le16(raw, 62, 0);
        test_put_le16(raw, 66, (uint16_t)(4u << 10));
        test_put_le16(raw, 70, 0xfffeu);
        raw[74] = scenario == 2 ? 23u : 9u;
        raw[75] = 0xffu;
        test_put_le16(raw, 76, 40u);
        csb_v1_runtime_init(&p, NULL);
        csb_v1_character_init_default(&party);
        party.ChampionCount = 1;
        party.Champions[0].CurrentHealth = 100;
        party.PartyDirection = CSB_V1_DIR_NORTH;
        party.FreezeLifeTicks = scenario ? 2 : 0;
        (void)csb_v1_runtime_set_party_state(&p, &party);
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = 1;
        p.party_y = 2;
        p.party_dir = CSB_V1_DIR_NORTH;
        DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
        CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                  &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) == 1 &&
              csb_v1_runtime_process_input_queue(
                  &p, &queue, 0, 0, 0, &result) == 1 &&
              result.movement_blocked_by_group,
              "F0366 detects the occupied destination");
        next = find_queued_event_type(&p, DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT);
        if (scenario == 1) {
            CHECK(next < 0 && !result.movement_group_reaction_scheduled,
                  "F0209 ignores a frozen non-archenemy's direct C31 request");
        } else {
            CHECK(next >= 0 && result.movement_group_reaction_scheduled &&
                  DM1_MAP_TIME_TIME(p.timeline_queue.events[next].map_time) == 1u &&
                  p.timeline_queue.events[next].priority ==
                      (scenario == 2 ? 243u : 234u),
                  "F0209 schedules C31 with source priority and archenemy immunity");
        }
    }
}

static void test_c31_party_bump_enters_attack_and_clears_stale_group_work(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 event;

    printf("\n-- CSB C31 party-bump reaction --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0xfffeu);
    raw[74] = 9u;                 /* Mummy: attack ticks are known. */
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0u);   /* C0 wandering behavior. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Cell = 0;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].home_map_x = 0;
    profile.active_group_state[0].home_map_y = 1;

    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time + 10u);
    event.b_mapX = 1;
    event.b_mapY = 1;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C31 fixture queues stale future C37 group work");
    event.type = DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C31 fixture queues the adjacent-party reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C31 fixture dispatches the party-bump reaction");
    CHECK((test_get_le16(raw, 84) & 0x000fu) == 6u,
          "C31 changes an eligible non-fleeing group to C6 attack");
    CHECK(profile.active_group_state[0].home_map_x == 0 &&
              profile.active_group_state[0].home_map_y == 1,
          "C31 attack entry preserves the F0183 home square");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0,
          "C31 deletes stale C37 group work before attack entry");
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1,
          "C31 attack entry schedules the first C38 creature attack event");
}

static void test_c31_flee_retarget_consumes_source_direction_roll(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 event;

    printf("\n-- CSB C31 party-bump reaction --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0xfffeu);
    raw[74] = 9u;                 /* Mummy: attack ticks are known. */
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0u);   /* C0 wandering behavior. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Cell = 0;

    /* F0209 computes F0228 before the C31 branch, even for a fleeing
     * group which only retargets. Same column consumes one 16-bit draw. */
    test_put_le16(raw, 84, 5u);
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x12345678u;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 1;
    event.b_mapY = 1;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C31 flee fixture queues reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "C31 flee fixture dispatches");
    CHECK((test_get_le16(raw, 84) & 0x000fu) == 5u,
          "C31 leaves fleeing group in C5");
    CHECK(profile.csbwin_random_seed ==
          (UINT32_C(0x12345678) * UINT32_C(0xbb40e62d) + UINT32_C(11)),
          "F0209 computes F0228 before returning from C31 flee");
}

/* ReDMCSB GROUP.C F0209:2040-2044,2154-2240: C29 starts with one absolute
 * M004 direction and escapes danger through the ordinary F0202/F0267 move
 * transaction, rather than entering the C37 perception state machine. */
static void test_c31_grey_lord_attack_ticks_are_media_specific(void)
{
    const CSB_V1_VariantId variants[4] = {
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_AMIGA31_EN,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_ST_F20E
    };
    int index;
    for (index = 0; index < 4; ++index) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[128];
        struct DM1_Event_V1 event;
        int can_attack = index == 3;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[4] = 70;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(1, 1)] =
            (uint8_t)((1u << 5) | 0x10u);
        test_put_le16(raw, 60 + 1 * 2, 0);
        test_put_le16(raw, 66, (uint16_t)(4u << 10));
        test_put_le16(raw, 70, THING_ENDOFLIST);
        test_put_le16(raw, 72, THING_ENDOFLIST);
        raw[74] = 26u;
        raw[75] = 0xffu;
        test_put_le16(raw, 76, 180u);
        test_put_le16(raw, 84, 0u);
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = variants[index];
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 1;
        profile.party_y = 2;
        profile.champion_count = 1;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderIndex = 0;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT;
        event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        event.b_mapX = 1;
        event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "Grey Lord C31 queues");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "Grey Lord C31 dispatches");
        CHECK(((test_get_le16(raw, 84) & 15u) == 6u) == can_attack &&
                  (count_queued_event_type(
                      &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) > 0) ==
                      can_attack,
              "C31 respects the media-specific Grey Lord AttackTicks");
    }
}

static void test_c29_danger_reaction_uses_absolute_escape_direction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 event;
    uint32_t expected_random_state;

    printf("\n-- CSB C29 danger reaction --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;   /* Mummy. */
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0u);   /* C0 wander. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 0;
    profile.champion_count = 1;
    profile.csbwin_character_tail_invisible = 1u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 29u;
    expected_random_state =
        29u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_random_state =
        expected_random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);

    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 0;
    event.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C29 fixture queues the danger reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C29 fixture dispatches the danger reaction");
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C29 uses its absolute M004 east escape direction");
    CHECK(profile.csbwin_random_seed == expected_random_state,
          "C29 consumes its direction and source C37-delay M004 draws");
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 1,
          "C29 escape schedules a follow-up C37 group update");
}

/* ReDMCSB GROUP.C F0209:2024-2026: an already-attacking or fleeing group
 * ignores C30 entirely.  Keep this raw C04 fixture separate from the C29
 * move test: no C30 branch may consume G0349 or manufacture a C37 here. */
static void test_c30_projectile_reaction_ignores_attacking_group(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 event;

    printf("\n-- CSB C30 projectile reaction attack ignore --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 6u); /* C6 attack. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 29u;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 0;
    event.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C30 fixture queues projectile reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C30 fixture dispatches projectile reaction");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == 0xffffu,
          "C30 leaves an attacking group linked at its source square");
    CHECK(profile.csbwin_random_seed == 29u,
          "C30 attack-ignore branch consumes no shared RNG");
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0,
          "C30 attack-ignore branch does not manufacture C37 work");
}

/* ReDMCSB GROUP.C F0200:1315-1415 and F0209:2027-2031: on the 3/4 C30
 * path, a normal (non-side-attack) group cannot see a party behind its
 * facing, even when the raw F0199 route is clear.  It turns on a second M004
 * result but neither moves nor queues C37 work. */
static void test_c30_projectile_reaction_behind_facing_turns_without_moving(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 event;
    uint32_t expected_random_state;

    printf("\n-- CSB C30 projectile reaction behind-facing turn --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0x0200u); /* C0 wander; raw C04 faces south. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    /* A CSBWin ACTIVE_GROUP owns the live per-creature direction.  Its
     * north-facing receipt must win over the stale south-facing raw C04
     * direction above, so F0200 rejects the party at (0,2). */
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].directions = 0u; /* North. */
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    expected_random_state =
        1u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_random_state =
        expected_random_state * UINT32_C(0xbb40e62d) + UINT32_C(11);
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 0;
    event.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C30 behind-facing fixture queues projectile reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C30 behind-facing fixture dispatches projectile reaction");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == 0xffffu,
          "C30 behind-facing branch leaves the group on its source square");
    CHECK((test_get_le16(raw, 84) & 0x0300u) == 0x0300u,
          "C30 behind-facing branch applies its second M004 direction to the group");
    CHECK(profile.csbwin_random_seed == expected_random_state,
          "C30 behind-facing branch consumes exactly the gate and direction M004 draws");
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0,
          "C30 behind-facing branch does not manufacture C37 work");
}

/* ReDMCSB GROUP.C F0209:2027-2044: when the initial three-in-four C30 gate
 * admits a group that can see the party, its second M004 zero result falls
 * through to C29.  The escape therefore uses a third absolute M004 direction
 * and then consumes the normal post-move C37-delay draw. */
static void test_c30_projectile_reaction_visible_party_falls_through_to_c29(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 event;
    uint32_t expected_random_state;

    printf("\n-- CSB C30 visible-party danger fallthrough --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u; /* Mummy. */
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0x0200u); /* C0 wander; faces south. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    /* M004 sequence 2, 0, 1, 2: admit C30, admit its C29 fallthrough,
     * choose east for C29, then choose the C37 delay. */
    profile.csbwin_random_seed = 34u;
    expected_random_state = 34u;
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.b_mapX = 0;
    event.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C30 visible-party fixture queues projectile reaction");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C30 visible-party fixture dispatches projectile reaction");
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C30 visible-party second gate falls through to C29 east escape");
    CHECK(profile.csbwin_random_seed == expected_random_state,
          "C30 visible-party fallthrough preserves all four source M004 draws");
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 1,
          "C30 visible-party escape schedules its C37 group update");
}

/* ReDMCSB GROUP.C F0209:2153-2168 / BASE.C F0028,F0029: C37 wandering
 * consumes G0349 first for the one-bit movement gate and, only when admitted,
 * once more for an absolute two-bit direction.  The old bridge reseeded from
 * map/time and made direction relative to the C04 facing. */
static void test_csb_frozen_group_dispatch(void)
{
    static const int types[] = {
        DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        DM1_EVENT_UPDATE_ASPECT_GROUP,
        DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0
    };
    unsigned int i;
    for (i = 0; i < sizeof(types) / sizeof(types[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        CSB_V1_PartyState party;
        struct DM1_Event_V1 event;
        uint8_t raw[144];
        int next;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[4] = 70;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(0, 0)] = (1u << 5) | 0x10u;
        test_put_le16(raw, 60, 0);
        test_put_le16(raw, 62, 1);
        test_put_le16(raw, 64, 1);
        test_put_le16(raw, 66, (uint16_t)(4u << 10));
        test_put_le16(raw, 68, 0xffffu);
        test_put_le16(raw, 70, 0xfffeu);
        raw[74] = 9u; /* Mummy, MovementTicks = 21. */
        raw[75] = 0xffu;
        test_put_le16(raw, 76, 40u);
        test_put_le16(raw, 84, 0u);
        csb_v1_runtime_init(&p, NULL);
        csb_v1_character_init_default(&party);
        party.ChampionCount = 1;
        party.Champions[0].CurrentHealth = 100;
        party.FreezeLifeTicks = 2;
        CHECK(csb_v1_runtime_set_party_state(&p, &party) == 0,
              "Freeze group fixture installs the native party");
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = p.party_y = 2;
        memset(&event, 0, sizeof(event));
        event.type = (uint8_t)types[i];
        event.priority = 12;
        event.c_cell = 17;
        event.c_effect = 73; /* F0209's pending behavior/aspect ticks. */
        event.map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
        CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&p) == 1,
              "Frozen source group event is dispatched");
        next = find_queued_event_type(&p, types[i]);
        CHECK(next >= 0 &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[next].map_time) == 4u &&
              p.timeline_queue.events[next].priority == 234u &&
              p.timeline_queue.events[next].c_cell == 17u &&
              p.timeline_queue.events[next].c_effect == 73u &&
              p.party_state.FreezeLifeTicks == 1,
              "F0209 retries frozen group events after four ticks with C.Ticks intact");
    }
    /* Lord Chaos is immune to F0209's freeze gate. */
    {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        CSB_V1_PartyState party;
        struct DM1_Event_V1 event;
        uint8_t raw[144];
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[4] = 70;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(0, 0)] = (1u << 5) | 0x10u;
        test_put_le16(raw, 60, 0);
        test_put_le16(raw, 62, 1);
        test_put_le16(raw, 64, 1);
        test_put_le16(raw, 66, (uint16_t)(4u << 10));
        test_put_le16(raw, 68, 0xffffu);
        test_put_le16(raw, 70, 0xfffeu);
        raw[74] = 23u;
        raw[75] = 0xffu;
        test_put_le16(raw, 76, 40u);
        csb_v1_runtime_init(&p, NULL);
        csb_v1_character_init_default(&party);
        party.ChampionCount = 1;
        party.Champions[0].CurrentHealth = 100;
        party.FreezeLifeTicks = 2;
        (void)csb_v1_runtime_set_party_state(&p, &party);
        p.dungeon_handle = &dungeon;
        p.current_level = 0;
        p.party_x = p.party_y = 2;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 29;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
        CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&p) == 1 &&
              p.csbwin_random_seed != 29u,
              "F0209 processes the archenemy while Freeze Life is active");
    }
}

static void test_c37_wander_uses_shared_rng_absolute_direction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    uint32_t expected_random_state;
    uint32_t expected_c37_delay;
    int c37_event_index;

    printf("\n-- CSB C37 shared-RNG wandering direction --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;   /* Mummy: ordinary wandering C04. */
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0u); /* C0 wander, facing north. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 24u;
    /* Seed 24: F0228 draws first, F0028 is one, F0029 is east, then F0209 draws
     * M004_RANDOM(4) for the next C37 wakeup. */
    expected_random_state = 24u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11); /* C37 wakeup jitter after F0228 and the wander draws. */
    expected_c37_delay = ((expected_random_state >> 8u) & 3u) + 21u - 1u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 shared-RNG wander fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 shared-RNG wander fixture dispatches once");
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C37 uses absolute F0029 east rather than C04-relative facing");
    /* Mummy F0179: horizontal and vertical offsets and signs, aspect jitter. */
    for (int i = 0; i < 5; ++i)
        expected_random_state = expected_random_state *
            UINT32_C(0xbb40e62d) + UINT32_C(11);
    CHECK(profile.csbwin_random_seed == expected_random_state,
          "C37 preserves shared G0349 order through wander and C37 scheduling");
    c37_event_index = find_queued_group_boundary(&profile);
    CHECK(c37_event_index >= 0 &&
              queued_group_behavior_deadline(
                  &profile.timeline_queue.events[c37_event_index]) == expected_c37_delay,
          "C0 requeues C37 at M004_RANDOM(4) plus MovementTicks minus one");
    CHECK(c37_event_index >= 0 &&
              (profile.timeline_queue.events[c37_event_index].type ==
                   DM1_EVENT_UPDATE_ASPECT_GROUP ||
               profile.timeline_queue.events[c37_event_index].c_effect > 0u),
          "C0 preserves the next aspect boundary in the F0208 event");
}

/* ReDMCSB GROUP.C F0209:2174-2184 delays a legal C0 wander step until half
 * MovementTicks have elapsed since the active group's last move. */
static void test_c37_wander_respects_last_move_cadence(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    uint32_t expected_random_state;
    uint32_t expected_delay;
    int c37_event_index;

    printf("\n-- CSB C37 wander movement cadence --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 24u;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].prior_map_x = 0;
    profile.active_group_state[0].prior_map_y = 1;
    profile.active_group_state[0].last_move_time = 0u;
    /* Dispatch is at tick 0: elapsed is zero, leaving (21 >> 1) = 10 ticks. */
    expected_random_state = 24u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11);
    expected_random_state = expected_random_state * UINT32_C(0xbb40e62d) +
        UINT32_C(11); /* C37 wakeup jitter after F0228 and the wander draws. */
    expected_delay = ((expected_random_state >> 8u) & 3u) + 10u - 1u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 cadence fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 cadence fixture dispatches once");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == 0xffffu,
          "C0 does not move before half MovementTicks have elapsed");
    CHECK(profile.active_group_state[0].last_move_time == 0u,
          "deferred C0 movement preserves LastMoveTime");
    CHECK(profile.active_group_state[0].prior_map_x == 0 &&
              profile.active_group_state[0].prior_map_y == 1,
          "deferred C0 movement preserves the previous square");
    /* Mummy F0179: horizontal and vertical offsets and signs, aspect jitter. */
    for (int i = 0; i < 5; ++i)
        expected_random_state = expected_random_state *
            UINT32_C(0xbb40e62d) + UINT32_C(11);
    CHECK(profile.csbwin_random_seed == expected_random_state,
          "deferred C0 movement preserves source RNG draw order");
    c37_event_index = find_queued_group_boundary(&profile);
    CHECK(c37_event_index >= 0 &&
              queued_group_behavior_deadline(
                  &profile.timeline_queue.events[c37_event_index]) == expected_delay,
          "deferred C0 movement schedules remaining cadence plus source jitter");
}

/* ReDMCSB routes C7 through T0209061 too; hidden-target walking retains the
 * base interval, then applies the same half-interval LastMoveTime gate. */
static void test_c37_hidden_approach_respects_last_move_cadence(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    int event_index;
    unsigned int ticks;

    printf("\n-- CSB C37 hidden C7 movement cadence --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = (uint8_t)(1u << 5);
    raw[real_format_square_offset(0, 2)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 62, 1u);
    test_put_le16(raw, 64, 1u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, (uint16_t)((1u << 5) | 7u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2; /* Behind the north-facing C7 group. */
    profile.champion_count = 1;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].target_map_x = 0;
    profile.active_group_state[0].target_map_y = 1;
    profile.active_group_state[0].last_move_time = 0u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "hidden C7 cadence fixture queues its behavior event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "hidden C7 cadence fixture dispatches once");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 0) ==
              (int)(4u << 10),
          "hidden C7 keeps its group in place before half MovementTicks");
    CHECK(profile.active_group_state[0].last_move_time == 0u,
          "hidden C7 deferral preserves LastMoveTime");
    event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    CHECK(event_index >= 0 &&
              DM1_MAP_TIME_TIME(profile.timeline_queue.events[event_index].map_time) >= 9u &&
              DM1_MAP_TIME_TIME(profile.timeline_queue.events[event_index].map_time) <= 12u,
          "hidden C7 deferral schedules remaining half-interval plus jitter");

    for (ticks = 0u; ticks < 16u &&
         csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 0) ==
             (int)(4u << 10); ++ticks) {
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "hidden C7 cadence retry advances one tick");
    }
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 1) ==
              (int)(4u << 10) &&
              profile.active_group_state[0].last_move_time >= 10u,
          "hidden C7 moves when the shared half-interval cadence expires");
}

/* GROUP.C F0202:1527-1538 rejects an open group-scope C05 before the C37
 * move when a wary creature is absent from TargetMapIndex's raw allowed-type
 * list.  The previous generic C37 gate moved it into the teleporter. */
static void test_c37_wary_creature_rejects_disallowed_teleporter(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 wary teleporter admission --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 70;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[4] = 76;
    dungeon.thing_type_counts[4] = 1;
    /* Target map 0 admits no creature types: its metadata starts directly
     * after the 3x3 square bank at byte 9. */
    dungeon.map_creature_type_count[0] = 0;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 2);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, (uint16_t)(1u << 10));
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0x2000u); /* C05 Scope includes groups. */
    test_put_le16(raw, 74, 0u);      /* TargetMapIndex = 0. */
    test_put_le16(raw, 76, 0xfffeu);
    raw[80] = 22u; /* Demon: Properties high nibble B, wariness 11. */
    raw[81] = 0xffu;
    test_put_le16(raw, 82, 40u);
    test_put_le16(raw, 90, 0u); /* C0 wandering. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 29u; /* F0029 chooses east. */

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
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == (uint16_t)(1u << 10),
          "C37 keeps a disallowed wary creature outside the group teleporter");
}

static void test_c37_group_approach_turns_moved_group_per_creature(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    uint16_t directions;

    printf("\n-- CSB C37 moved-group per-creature turn --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0u);
    raw[74] = 9u;    /* Mummy: ordinary two-creature group. */
    raw[75] = 0x04u; /* creature 0 cell 0, creature 1 cell 1. */
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 78, 40u);
    test_put_le16(raw, 84, (uint16_t)(0x0200u | (1u << 5) | 7u)); /* C7, dir south. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 moved-group turn fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 moved-group turn fixture dispatches the approach event");

    directions = profile.active_group_state[0].directions;
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C37 moved-group turn fixture moves the group to the target square");
    CHECK(((test_get_le16(raw, 84) >> 8) & 0x03u) == 2u,
          "C37 moved-group turn fixture writes raw C04 target-facing direction");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 1 &&
              ((directions & 0x0003u) == 2u),
          "C37 moved-group retains its party-facing direction");
}

static void test_c37_archenemy_double_move_requests_buzz(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    int event_index;

    printf("\n-- CSB C37 archenemy double-move buzz --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_heights[0] = 4;
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[4] = 72;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = 0u; /* Wall blocks first step. */
    raw[4] = 0u; /* Width 3, height 4 in this fixture; block east. */
    raw[real_format_square_offset(0, 2)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xffffu);
    test_put_le16(raw, 72, 0xfffeu);
    test_put_le16(raw, 74, 0u);
    raw[76] = 23u;   /* C23 Lord Chaos: ARCHENEMY in G0243. */
    raw[77] = 0xffu; /* Single centered creature. */
    test_put_le16(raw, 78, 210u);
    test_put_le16(raw, 86, 0x0207u); /* C7, dir south. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 3;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 0, 3, 2);

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 archenemy double-move fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 archenemy double-move fixture dispatches the approach event");

    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              csb_v1_dungeon_get_first_thing(
                  &dungeon,
                  0,
                  0,
                  2) == (int)(4u << 10),
          "C37 archenemy double-move skips the blocked first square and lands two squares away");
    CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_BUZZ &&
              profile.audio_runtime.totalRequests == 1u,
          "C37 archenemy double-move requests prioritized M560 buzz at the landing square");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 2 &&
              profile.active_group_state[0].prior_map_x == 0 &&
              profile.active_group_state[0].prior_map_y == 0,
          "C37 archenemy double-move updates native active-group current and prior square");
    event_index = find_queued_group_boundary(&profile);
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].b_mapX == 0 &&
              profile.timeline_queue.events[event_index].b_mapY == 2,
          "C37 archenemy double-move requeues behavior from the landing square");
}

static void test_c37_f0204_fluxcage_alternate_candidate(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    int terrain;

    for (terrain = 0; terrain < 3; ++terrain) {
    printf("\n-- CSB C37 F0204 Fluxcage alternate candidate --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_widths[0] = 5;
    dungeon.level_heights[0] = 5;
    dungeon.square_first_thing_base = 72;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[4] = 80;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[15] = 96;
    dungeon.thing_type_counts[15] = 1;
    raw[2 * 5 + 1] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[2 * 5 + 2] = (uint8_t)(terrain == 0 ? ((1u << 5) | 0x10u)
        : terrain == 1 ? ((2u << 5) | 0x10u) /* closed pit */
        : ((6u << 5) | 0x14u)); /* open fakewall */
    raw[1 * 5 + 1] = 0u; /* West blocks the ordinary single step. */
    raw[3 * 5 + 1] = 0u; /* East blocks the ordinary single step. */
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 60 + 2 * 2, 0);
    test_put_le16(raw, 60 + 3 * 2, 2);
    test_put_le16(raw, 60 + 4 * 2, 2);
    test_put_le16(raw, 72, (uint16_t)(4u << 10));
    test_put_le16(raw, 74, (uint16_t)(15u << 10));
    test_put_le16(raw, 76, 0xffffu);
    test_put_le16(raw, 80, 0xfffeu);
    raw[82] = 0u;
    raw[84] = 23u;
    raw[85] = 0xffu;
    test_put_le16(raw, 86, 210u);
    test_put_le16(raw, 94, 0x0207u);
    test_put_le16(raw, 96, 0xfffeu);
    test_put_le16(raw, 98, 50u); /* C050_EXPLOSION_FLUXCAGE. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 0; /* Behind the south-facing group; retain stored target. */
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  2, 1, 2, 4, 2);
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 1) ==
              (int)(4u << 10),
          "Fluxcage fixture links Lord Chaos at the expected source square");

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 2;
    ev.b_mapY = 1;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "Fluxcage fixture queues Lord Chaos C37");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "Fluxcage fixture dispatches Lord Chaos C37");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) ==
              (int)(15u << 10),
          "C050 Fluxcage is present on the skipped primary square");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 4, 1) ==
              (int)(4u << 10) &&
              profile.active_group_state_count == 1u &&
              profile.active_group_state[0].map_x == 4 &&
              profile.active_group_state[0].map_y == 1,
          "F0204 skips the primary Fluxcage and lands through its alternate candidate");
    CHECK(profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_BUZZ &&
              profile.audio_runtime.totalRequests == 1u,
          "successful Fluxcage-count fallback requests the landing buzz");
    }
}

static void test_c37_visible_diagonal_consumes_f0228(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 visible diagonal party starts pursuit --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u; /* Thing list on column 0, row 2. */
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = 11u; /* G0243 C255_IMMOBILE cannot take an F0202 step. */
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(0x0100u | (1u << 5))); /* C0, one creature, east. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 256u;
    profile.party_x = 1;
    profile.party_y = 1; /* Visible diagonal party, within this creature's sight range. */
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].directions = 0x0055u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.c_effect = 1u; /* Preserve the aspect deadline without another draw. */
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "visible-diagonal C37 fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "visible-diagonal C37 fixture dispatches once");
    CHECK((test_get_le16(raw, 98) & 0x000fu) == 7u &&
              profile.active_group_state[0].target_map_x == 1 &&
              profile.active_group_state[0].target_map_y == 1,
          "visible diagonal party changes C0 to C7 and stores its target");
    CHECK(profile.active_group_state[0].directions == 0x0055u &&
              (test_get_le16(raw, 98) & 0x0300u) == 0x0100u,
          "C0 to C7 leaves facing unchanged until the pursuit event");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 2) ==
              (int)(4u << 10) &&
              count_queued_event_type(
                  &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 1,
          "visible diagonal party does not wander and queues C37 pursuit");
    CHECK(profile.csbwin_random_seed ==
          (UINT32_C(256) * UINT32_C(0xbb40e62d) + UINT32_C(11)),
          "C37 computes F0228 before seeing the diagonal party");
}

static void test_c37_visible_diagonal_party_starts_pursuit(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 visible diagonal party starts pursuit --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u; /* Thing list on column 0, row 2. */
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = 11u; /* G0243 C255_IMMOBILE cannot take an F0202 step. */
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(0x0100u | (1u << 5))); /* C0, one creature, east. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 256u;
    profile.party_x = 1;
    profile.party_y = 1; /* Visible diagonal party, within this creature's sight range. */
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].directions = 0x0055u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "visible-diagonal C37 fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "visible-diagonal C37 fixture dispatches once");
    CHECK((test_get_le16(raw, 98) & 0x000fu) == 7u &&
              profile.active_group_state[0].target_map_x == 1 &&
              profile.active_group_state[0].target_map_y == 1,
          "visible diagonal party changes C0 to C7 and stores its target");
    CHECK(profile.active_group_state[0].directions == 0x0055u &&
              (test_get_le16(raw, 98) & 0x0300u) == 0x0100u,
          "C0 to C7 leaves facing unchanged until the pursuit event");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 2) ==
              (int)(4u << 10) &&
              count_queued_event_type(
                  &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 1,
          "visible diagonal party does not wander and queues C37 pursuit");
    {
        int event_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].c_effect > 0u,
              "C0 to C7 carries the source aspect deadline through F0208");
    }
    profile.active_group_state[0].last_move_time = profile.game_time;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "visible C7 pursuit dispatches at the next source behavior event");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 0, 2) ==
              (int)(4u << 10),
          "visible C7 waits for the half of its halved run interval");
    {
        int c37_index = find_queued_group_boundary(&profile);
        uint32_t c37_delay = c37_index >= 0
            ? queued_group_behavior_deadline(
                  &profile.timeline_queue.events[c37_index]) - profile.game_time
            : 0u;
        CHECK(c37_index >= 0 && c37_delay >= 49u && c37_delay <= 50u,
              "immobile visible C7 schedules its halved fallback interval");
        CHECK(c37_index >= 0 &&
                  profile.timeline_queue.events[c37_index].type ==
                      DM1_EVENT_UPDATE_ASPECT_GROUP &&
                  profile.timeline_queue.events[c37_index].c_effect > 0u,
              "F0208 selects the earlier C32 aspect boundary and carries C37 ticks");
    }
}


static void test_c32_visible_adjacent_party_enters_attack(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C32 visible adjacent party enters attack --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u;
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = 11u;
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(1u << 5));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 1;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].directions = 0u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_ASPECT_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "visible-adjacent C32 fixture queues the source event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "visible-adjacent C32 fixture dispatches once");
    CHECK((test_get_le16(raw, 98) & 0x000fu) == 6u,
          "C32 promotes a visible adjacent attacker to C6 immediately");
    CHECK(find_queued_event_type(
              &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) >= 0,
          "C32 attack transition expands into source C38 creature work");

    /* Same visible group, but the party is diagonally adjacent: M038 is 2,
     * so C32 may retarget to approach, never immediately enter attack. */
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u;
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = 11u;
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(1u << 5));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 1;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].directions = 0u;
    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_ASPECT_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "diagonal C32 fixture dispatches the source event");
    CHECK((test_get_le16(raw, 98) & 0x000fu) == 7u &&
              find_queued_event_type(&profile,
                  DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) < 0,
          "C32 diagonal visibility approaches without entering C6 attack");

    /* GROUP.C F0209:2080 uses the non-attacking animation high nibble when
     * the party is farther than three squares, then F0208 carries the
     * remaining behavior ticks on whichever boundary comes first. */
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u;
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = 11u;
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(1u << 5));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 6;
    profile.party_y = 6;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_ASPECT_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    ev.c_effect = 4u;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "distant non-attacking C32 runs its source aspect deadline branch");
    {
        int index = find_queued_group_boundary(&profile);
        CHECK(index >= 0 &&
                  profile.timeline_queue.events[index].type ==
                      DM1_EVENT_UPDATE_ASPECT_GROUP &&
                  DM1_MAP_TIME_TIME(
                      profile.timeline_queue.events[index].map_time) == 1u &&
                  profile.timeline_queue.events[index].c_effect == 3u,
              "F0208 carries P0430 as remaining behavior ticks after distant C32");
    }
}

static void test_c37_wander_follows_fresh_party_scent(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 F0201 fresh scent pursuit --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 84;
    dungeon.thing_type_counts[4] = 1;
    raw[2] |= 0x10u;
    test_put_le16(raw, 60, 0u);
    test_put_le16(raw, 62, 1u);
    test_put_le16(raw, 64, 1u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[88] = CREATURE_TYPE_RED_DRAGON;
    raw[89] = 0xffu;
    test_put_le16(raw, 90, 40u);
    test_put_le16(raw, 98, (uint16_t)(1u << 5));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.dungeon_view_palette_index = 14u;
    profile.csbwin_character_tail_invisible = 1u;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].last_move_time = (uint32_t)-127;
    profile.pc34_party_scents.count = 2u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){0u, 2u, 0u, 60u};
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){1u, 2u, 0u, 60u};

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 2;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "scent fixture queues C37");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "scent fixture dispatches C37");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 2) ==
              (int)(4u << 10),
          "wandering group follows the next qualifying G0407 scent entry");
}

static void test_c37_back_facing_party_does_not_trigger_attack(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 back-facing party cannot trigger attack --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = (uint8_t)(1u << 5);
    raw[real_format_square_offset(0, 2)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0u);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, (uint16_t)((1u << 5) | 7u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    /* The party is on the same column, but behind the north-facing group.
     * ReDMCSB F0200 must reject it as an attack target despite the shared axis. */
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].prior_map_x = 0;
    profile.active_group_state[0].prior_map_y = 0;
    profile.active_group_state[0].home_map_x = 0;
    profile.active_group_state[0].home_map_y = 0;
    profile.active_group_state[0].directions = 0u; /* North. */
    profile.active_group_state[0].target_map_x = 0;
    profile.active_group_state[0].target_map_y = 1;
    profile.active_group_state[0].last_move_time = profile.game_time - 127u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 stored-target fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 stored-target fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10),
          "C37 stored-target fixture moves toward prior visible target");
    CHECK((test_get_le16(raw, 84) & 0x000fu) == 7u &&
              count_queued_event_type(
                  &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 0 &&
              count_queued_event_type(
                  &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1) == 0,
          "C37 back-facing party does not enter attack or queue C38 work");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 1 &&
              profile.active_group_state[0].prior_map_x == 0 &&
              profile.active_group_state[0].prior_map_y == 0 &&
              profile.active_group_state[0].target_map_x == 0 &&
              profile.active_group_state[0].target_map_y == 1,
          "C37 back-facing party preserves the last-seen target");
}

static void test_c37_hidden_approach_uses_ordered_fallback(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    uint32_t c37_delay_ticks;
    int event_index;

    printf("\n-- CSB C37 hidden target ordered F0202 fallback --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = 0u; /* F0202 blocks east. */
    raw[real_format_square_offset(0, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 0 * 2, 0u);
    test_put_le16(raw, 60 + 1 * 2, 2u);
    test_put_le16(raw, 60 + 2 * 2, 2u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 70, 0xfffeu);
    raw[72] = 0u;
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, (uint16_t)((1u << 5) | 7u)); /* C7, facing north. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2; /* Behind the north-facing group; F0200 rejects it. */
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 29u;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].prior_map_x = 0;
    profile.active_group_state[0].prior_map_y = 0;
    profile.active_group_state[0].home_map_x = 0;
    profile.active_group_state[0].home_map_y = 0;
    profile.active_group_state[0].directions = 0u;
    profile.active_group_state[0].target_map_x = 2;
    profile.active_group_state[0].target_map_y = 0;
    profile.active_group_state[0].last_move_time = profile.game_time - 127u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 fallback fixture queues the hidden-target approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 fallback fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == 0xfffeu &&
              test_get_le16(raw, 68) == (uint16_t)(4u << 10) &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 1,
          "C37 blocked east primary falls back to the open south route");
    CHECK(profile.active_group_state[0].target_map_x == 2 &&
              profile.active_group_state[0].target_map_y == 0 &&
              (test_get_le16(raw, 84) & 0x000fu) == 7u,
          "C37 fallback keeps the stored target and approach behavior");
    event_index = find_queued_group_boundary(&profile);
    c37_delay_ticks = event_index >= 0
        ? queued_group_behavior_deadline(
              &profile.timeline_queue.events[event_index]) - profile.game_time
        : 0u;
    CHECK(event_index >= 0 && c37_delay_ticks >= 19u &&
              c37_delay_ticks <= 22u,
          "hidden C7 last-seen walking retains full MovementTicks with C37 delay jitter");
}

static void test_c37_f0202_exhaustion_preserves_group(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;

    printf("\n-- CSB C37 blocked group movement retains F0206 behavior --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 2;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(1, 0)] = 0u;
    raw[real_format_square_offset(0, 2)] = 0u;
    raw[real_format_square_offset(1, 1)] = 0u;
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 2);
    test_put_le16(raw, 60 + 2 * 2, 2);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, (uint16_t)((4u << 10) | 1u));
    test_put_le16(raw, 70, 0xfffeu);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 84, 0x0207u);
    test_put_le16(raw, 86, 0xfffeu);
    raw[90] = 9u;
    raw[91] = 0xffu;
    test_put_le16(raw, 92, 40u);
    test_put_le16(raw, 100, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 blocked-destination fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 blocked-destination fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == ((uint16_t)(4u << 10) | 1u),
          "F0209 leaves both groups linked when every F0202 direction is blocked");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) > 0,
          "F0206 preserves the ordinary C37 requeue after blocked movement");
    CHECK(find_queued_event_type(&profile, DM1_EVENT_MOVE_GROUP_SILENT) < 0,
          "C37 F0202 exhaustion does not transfer ownership to the C60 retry");
}

static void test_c37_vertical_material_door_blocks_short_creature(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 ev;
    int event_index;

    printf("\n-- CSB C37 vertical material-door short-creature gate --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[0] = 70;
    dungeon.thing_type_counts[0] = 1;
    dungeon.thing_data_bases[4] = 74;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    /* GROUP.C F0202:1540-1564: C00.Vertical compares state C2 against this
     * Stone Golem's M051 height one, so it must remain blocked. */
    raw[real_format_square_offset(0, 1)] =
        (uint8_t)((4u << 5) | 0x10u | 2u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0u);
    test_put_le16(raw, 70, 0xfffeu); /* C00 door's Next */
    test_put_le16(raw, 72, 0x0020u); /* vertical C00 door */
    test_put_le16(raw, 74, 0xfffeu);
    raw[78] = 9u;
    raw[79] = 0xffu;
    test_put_le16(raw, 80, 40u);
    test_put_le16(raw, 88, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 vertical-material-door fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 vertical-material-door fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 68) == 0u,
          "C37 vertical-material-door fixture blocks the height-one group");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 0,
          "C37 vertical-material-door fixture preserves active-group ownership");
    event_index = find_queued_group_boundary(&profile);
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].b_mapX == 0 &&
              profile.timeline_queue.events[event_index].b_mapY == 0,
          "C37 vertical-material-door fixture requeues behavior at the source");
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].type ==
                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
          "F0208 selects the earlier C37 behavior boundary when it precedes C32");
}

/* F0209 sets priority from raw MovementTicks before replacing 255 by
 * 100 for its reaction-delay calculation. A F31 Grey Lord is immobile. */
static void test_f0209_immobile_reaction_priority(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    int reaction_index;
    const struct DM1_Event_V1 *reaction;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[0] = 70;
    dungeon.thing_type_counts[0] = 1;
    dungeon.thing_data_bases[4] = 74;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 1)] = (uint8_t)((4u << 5) | 0x10u | 2u);
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 66, 0u);
    test_put_le16(raw, 70, (uint16_t)(4u << 10));
    test_put_le16(raw, 72, 0x0020u);
    test_put_le16(raw, 74, THING_ENDOFLIST);
    raw[78] = 26u;
    raw[79] = 0xffu;
    test_put_le16(raw, 80, 40u);
    test_put_le16(raw, 88, 0x0207u);
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 2;
    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 1, 0, 0);
    queue_square_event(&profile, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_CLEAR, 0, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "F31 immobile group door collision dispatches");
    reaction_index = find_queued_event_type(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE);
    reaction = reaction_index >= 0 ? &profile.timeline_queue.events[reaction_index] : NULL;
    CHECK(reaction && reaction->priority == 0u,
          "F0209 immobile C29 retains priority 255 - raw MovementTicks");
}

/* GROUP.C F0209 ignores direct reactions while life is frozen, except
 * for archenemies. F0241 still performs the door collision itself. */
static void test_f0209_frozen_impact_reaction(void)
{
    static const uint8_t types[] = {2u, 23u};
    unsigned int n;
    for (n = 0; n < sizeof(types) / sizeof(types[0]); ++n) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[128];
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[0] = 70;
        dungeon.thing_type_counts[0] = 1;
        dungeon.thing_data_bases[4] = 74;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(0, 1)] = (uint8_t)((4u << 5) | 0x10u | 2u);
        test_put_le16(raw, 60, 0);
        test_put_le16(raw, 66, 0u);
        test_put_le16(raw, 70, (uint16_t)(4u << 10));
        test_put_le16(raw, 72, 0x0020u);
        test_put_le16(raw, 74, THING_ENDOFLIST);
        raw[78] = types[n];
        raw[79] = 0xffu;
        test_put_le16(raw, 80, 40u);
        test_put_le16(raw, 88, 0x0207u);
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 2;
        profile.party_y = 2;
        profile.party_state_valid = 1;
        profile.party_state.FreezeLifeTicks = 10;
        seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                      0, 0, 1, 0, 0);
        queue_square_event(&profile, DM1_EVENT_DOOR_ANIMATION, DM1_EFFECT_CLEAR, 0, 1);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "F0241 frozen-life door collision dispatches");
        CHECK(count_queued_event_type(&profile,
                  DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == (n == 1 ? 1 : 0),
              "F0209 frozen direct reaction is ignored except for an archenemy");
    }
}

static void test_f0241_vertical_door_group_collision(void)
{
    for (int lethal = 0; lethal <= 1; ++lethal)
    for (int saved = 0; saved <= 1; ++saved)
    for (int door_state = 1; door_state <= 2; ++door_state) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[128];
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[0] = 70;
        dungeon.thing_type_counts[0] = 1;
        dungeon.thing_data_bases[4] = 74;
        dungeon.thing_type_counts[4] = 1;
        raw[real_format_square_offset(0, 1)] =
            (uint8_t)((4u << 5) | 0x10u | door_state);
        test_put_le16(raw, 60, 0);
        test_put_le16(raw, 66, 0u);
        test_put_le16(raw, 70, (uint16_t)(4u << 10));
        test_put_le16(raw, 72, 0x0020u); /* vertical */
        test_put_le16(raw, 74, THING_ENDOFLIST);
        test_put_le16(raw, 76, THING_ENDOFLIST);
        raw[78] = 2u; /* material creature, M051 height 2 */
        raw[79] = 0xffu;
        test_put_le16(raw, 80, lethal ? 1u : 40u);
        test_put_le16(raw, 88, 0x0207u);
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 2;
        profile.party_y = 2;
        seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                      0, 1, 1, 0, 0);
        if (saved) {
            CSB_V1_CSBWin512TimerSummary *timer = &profile.csbwin_timers[0];
            profile.csbwin_body_runtime_summary_valid = 1;
            profile.csbwin_num_timer = 1;
            profile.csbwin_timer_summary_count = 1;
            profile.csbwin_timer_summary_total = 1;
            profile.csbwin_max_timers = 1;
            profile.csbwin_timer_queue_summary_total = 1;
            profile.csbwin_timer_queue_summary_count = 1;
            profile.csbwin_timer_queue[0] = 0;
            timer->valid = 1;
            timer->source_index = 0;
            timer->function = DM1_EVENT_DOOR_ANIMATION;
            timer->ubyte6 = 0;
            timer->ubyte7 = 1;
            timer->ubyte9 = DM1_EFFECT_CLEAR;
            CHECK(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 1,
                  "F0241 saved timer materializes");
        } else {
            queue_square_event(&profile, DM1_EVENT_DOOR_ANIMATION,
                               DM1_EFFECT_CLEAR, 0, 1);
        }
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "F0241 closing door dispatches");
        if (lethal && door_state == 2) {
            CHECK(test_get_le16(raw, 74) == 0xffffu && count_queued_event_type(
                      &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 0,
                  "F0241 killed group has no danger reaction");
        } else if (lethal) {
            CHECK(count_queued_event_type(
                      &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 0,
                  "unhit group has no reaction");
        } else if (door_state == 1) {
            CHECK((raw[real_format_square_offset(0, 1)] & 7u) == 2u &&
                      test_get_le16(raw, 80) == 40u && count_queued_event_type(
                          &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 0,
                  "vertical door closes below the creature height without impact");
        } else {
            CHECK((raw[real_format_square_offset(0, 1)] & 7u) == 1u &&
                      test_get_le16(raw, 80) < 40u && count_queued_event_type(
                          &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 1,
                  "F0241 damages the group and opens one step at its height");
            if (saved) {
                CHECK(profile.csbwin_timers[0].ubyte9 == DM1_EFFECT_CLEAR &&
                          profile.csbwin_timers[0].time == profile.game_time + 1u,
                      "F0241 saved collision retains CLEAR and next deadline");
            }
            CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                      (raw[real_format_square_offset(0, 1)] & 7u) == 1u,
                  "F0241 waits one full tick after a creature collision");
            CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                      (raw[real_format_square_offset(0, 1)] & 7u) == 2u,
                  "F0241 retries CLEAR two ticks after a creature collision");
        }
    }
}

static void test_c37_blocked_wall_mirrors_half_square_pair_direction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 ev;
    uint16_t directions;

    printf("\n-- CSB C37 blocked-wall half-square direction mirror --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 68;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = 0u;
    raw[real_format_square_offset(1, 0)] = 0u;
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, 0u);
    raw[72] = CREATURE_TYPE_PAIN_RAT;
    raw[73] = 0x04u;
    test_put_le16(raw, 74, 40u);
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 82, (uint16_t)(0x0200u | (1u << 5) | 7u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 0, 2, 1);
    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 half-square fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 half-square fixture dispatches the approach event");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid,
          "C37 half-square fixture creates native active-group state");
    directions = profile.active_group_state[0].directions;
    CHECK(((directions & 0x0003u) == ((directions >> 2) & 0x0003u)) &&
              ((directions & 0x0003u) == 2u),
          "C37 half-square fixture preserves the party-facing direction for both creatures");
}

static void test_c37_half_square_direction_debounces_same_tick(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    struct DM1_Event_V1 ev;
    uint16_t directions;

    printf("\n-- CSB C37 half-square same-tick direction debounce --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 68;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] = 0u;
    raw[real_format_square_offset(1, 0)] = 0u;
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, 0u);
    raw[72] = CREATURE_TYPE_PAIN_RAT;
    raw[73] = 0x04u;
    test_put_le16(raw, 74, 40u);
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 82, (uint16_t)(0x0200u | (1u << 5) | 7u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 0, 2, 1);
    /* Only the two half-square creatures are turned by F0206. */
    profile.active_group_state[0].directions = 0x00a5u;
    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 half-square debounce fixture queues first event");
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 half-square debounce fixture queues second same-tick event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 half-square debounce fixture dispatches same-tick events");
    directions = profile.active_group_state[0].directions;
    CHECK(profile.active_group_state_count == 1u &&
              profile.half_square_direction_debounce_valid &&
              profile.half_square_direction_debounce_time == 0u &&
              profile.half_square_direction_debounce_group ==
                  (uint16_t)(4u << 10),
          "C37 half-square debounce records source-style group/time marker");
    CHECK(directions == 0x00aau,
          "C37 half-square debounce keeps both same-tick updates facing the stored target");
}

static void test_c37_attack_entry_turns_active_group_per_creature(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[144];
    struct DM1_Event_V1 ev;
    uint16_t group_flags;
    uint16_t directions;

    printf("\n-- CSB C37 attack-entry per-creature turn --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 68;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70, 0u);
    raw[72] = 3u;    /* Wizard Eye: side attack, one-step turn is observable. */
    raw[73] = 0x00u; /* Two creatures split across cells 0 and 0. */
    test_put_le16(raw, 74, 40u);
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 82, (uint16_t)(1u << 5)); /* C0, facing north. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 1;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 attack-entry fixture queues the behavior event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 attack-entry fixture dispatches the behavior event");

    group_flags = test_get_le16(raw, 82);
    directions = profile.active_group_state[0].directions;
    CHECK((group_flags & 0x000fu) == 6u,
          "C37 attack-entry mutates visible wander group to attack");
    CHECK(((group_flags >> 8) & 0x03u) == 2u,
          "C37 attack-entry raw C04 direction stores target-facing south");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              ((directions & 0x0003u) == 1u ||
               (directions & 0x0003u) == 3u),
          "C37 attack-entry applies F0205 one-step turn to creature 0");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1) == 1,
          "C37 attack-entry queues per-creature C38/C39 attacks");
}

static void test_c38_signed_luck_snapshot(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    int observed_change[2] = {0, 0};
    for (int trial = 0, i = 0; trial < 128; ++trial) {
        int case_index = trial / 64;
        int seed = trial % 64;
        uint16_t *luck;
        make_real_format_corridor_text_generator_dungeon(
            &dungeon,
            raw,
            sizeof(raw));
        raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
        test_put_le16(raw, 68, (uint16_t)(4u << 10));
        test_put_le16(raw, 82, 0xfffeu);
        raw[86] = 15u;       /* C15 Magenta Worm: poisonAttack=35 */
        raw[87] = 0xffu;
        test_put_le16(raw, 88, 39u);
        test_put_le16(raw, 96, (uint16_t)((2u << 8) | 6u));
        /* C6 attack, one creature already facing the adjacent party. */

        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 1;
        profile.party_y = 2;
        profile.champion_count = 1;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderIndex = 0;
        profile.leader_index = 0;
        profile.party_state.Champions[0].CurrentHealth = 500;
        profile.party_state.Champions[0].MaximumHealth = 500;
        profile.party_state.Champions[0].Attributes = 0;
        profile.party_state.Champions[0].Cell = 0;
        for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
            profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
            profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
            profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
        }
        profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        dungeon.map_difficulty[0] = 7;
        profile.dungeon_view_palette_index = 5;
        profile.party_state.Champions[0].Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] = 110;
        profile.party_state.Champions[0].Skills[7] = 1;
        profile.party_state.Champions[0].SkillExperienceValid = 1;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 123u;
        profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MIN] = 10;
        profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX] = 50;

        luck = profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK];
        luck[CSB_V1_STAT_MIN] = case_index ? 246u : 0u; /* signed -10 */
        luck[CSB_V1_STAT_CUR] = case_index ? 251u : 0u; /* signed -5 */
        luck[CSB_V1_STAT_MAX] = 50;
        profile.csbwin_random_seed = (uint32_t)seed;
        profile.game_time = 200u + (uint32_t)seed * 17u;
        profile.timeline_queue.gameTick = profile.game_time;
        queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
                           DM1_EFFECT_SET, 1, 1);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "C38 signed-Luck attack dispatches");
        CHECK(luck[CSB_V1_STAT_CUR] == (case_index ? 251u : 0u) ||
              luck[CSB_V1_STAT_CUR] == (case_index ? 253u : 2u),
              "F0308 uses signed current Luck and the actual bounds");
        observed_change[case_index] |= luck[CSB_V1_STAT_CUR] == (case_index ? 253u : 2u);
    }
    CHECK(observed_change[0] && observed_change[1],
          "C38 signed-Luck fixtures reach the F0308 update");
}

static void test_c38_poison_followup_and_c75_tick(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct DM1_TickDispatchResult_V1 dispatch;
    int expected_damage;
    int expected_wounds;
    int expected_poison;
    int expected_luck = 30;
    int poison_event_index;
    int poison_damage;
    uint32_t poison_c38_time;
    int i;

    printf("\n-- CSB C38 poison follow-up and C75 tick --\n");

    make_real_format_corridor_text_generator_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 68, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    raw[86] = 15u;       /* C15 Magenta Worm: poisonAttack=35 */
    raw[87] = 0xffu;
    test_put_le16(raw, 88, 39u);
    test_put_le16(raw, 96, (uint16_t)((2u << 8) | 6u));
    /* C6 attack, one creature already facing the adjacent party. */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.party_state.Champions[0].MaximumHealth = 500;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    dungeon.map_difficulty[0] = 7;
    profile.dungeon_view_palette_index = 5;
    profile.party_state.Champions[0].Statistics[CSB_V1_STAT_DEX][CSB_V1_STAT_CUR] = 110;
    profile.party_state.Champions[0].Skills[7] = 1;
    profile.party_state.Champions[0].SkillExperienceValid = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 123u;
    profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MIN] = 10;
    profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_MAX] = 50;

    /* Search source combat results after the nine group-selection draws. */
    for (i = 123; i < 8192; ++i) {
        uint32_t attack_seed = (uint32_t)i;
        for (int draw = 0; draw < 9; ++draw)
            (void)test_source_random(&attack_seed, 65536);
        expected_damage = expected_c38_native_combat_damage(
            &profile.party_state.Champions[0], 0, attack_seed,
            1, 1, 15, 0, &expected_wounds, &expected_poison,
            &expected_luck, 1, 14, 10);
        if (expected_damage > 0 && expected_poison > 1 && expected_luck != 30)
            break;
    }
    profile.csbwin_random_seed = (uint32_t)i;
    poison_c38_time = 219u;
    CHECK(expected_damage > 0 && expected_poison > 1,
          "poison C38 fixture produces damage and a pending poison attack");
    profile.game_time = poison_c38_time;
    profile.timeline_queue.gameTick = poison_c38_time;
    /* F0230 applies F0307 Vitality before passing the attack to F0322. */
    CHECK(F0734_COMBAT_GetStatisticAdjustedAttackForSource_Compat(
              30, 255, expected_poison, 0, &expected_poison),
          "F0230 adjusts the poison fixture using source Vitality");
    poison_damage = expected_poison >> 6;
    if (poison_damage < 1) poison_damage = 1;

    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "poison C38 attack dispatches on the adjacent group square");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1 &&
              dispatch.count == 1 &&
              dispatch.records[0].eventType ==
                  DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
          "poison C38 dispatch remains a creature-AI event");
    {
        const struct CreatureBehaviorProfile_Compat *creature = CREATURE_GetProfile_Compat(15);
        unsigned experience = creature ? ((creature->properties >> 8) & 15u) * 2u * 7u : 0u;
        CHECK(experience > 0 &&
              profile.party_state.Champions[0].SkillExperience[7] == experience &&
              profile.party_state.Champions[0].SkillExperience[0] == experience,
              "F0230 awards recent PARRY experience before the hit gate");
    }
    CHECK(profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR] ==
              expected_luck,
          "F0230 writes F0308's changed Luck to the native champion");
    CHECK(profile.party_state.Champions[0].CurrentHealth ==
              500 - expected_damage - poison_damage,
          "F0320 applies the queued C38 and F0322 poison damage together");
    CHECK(profile.party_state.Champions[0].PoisonDose ==
              (uint16_t)expected_poison &&
              profile.party_state.Champions[0].PoisonEventCount == 1u,
          "poison C38 stores poison dose and one pending C75 event");
    {
        int sound_index = find_queued_event_type(&profile, DM1_EVENT_PLAY_SOUND);
        CHECK(sound_index >= 0 &&
                  profile.timeline_queue.events[sound_index].c_effect == 9u &&
                  profile.timeline_queue.events[sound_index].b_mapX == 1u &&
                  profile.timeline_queue.events[sound_index].b_mapY == 2u &&
                  DM1_MAP_TIME_TIME(profile.timeline_queue.events[sound_index].map_time) ==
                      poison_c38_time + 1u,
              "F0230 queues champion zero damage sound at the party one tick later");
    }
    poison_event_index = find_queued_event_type(
        &profile,
        DM1_EVENT_POISON_CHAMPION);
    CHECK(poison_event_index >= 0 &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[poison_event_index].map_time) ==
                  poison_c38_time + 36u &&
              profile.timeline_queue.events[poison_event_index].priority == 0u &&
              (((unsigned)profile.timeline_queue.events[poison_event_index].b_mapX << 8) |
               profile.timeline_queue.events[poison_event_index].b_mapY) ==
                  (unsigned)(expected_poison - 1),
          "poison C38 schedules C75 with Attack-1 after 36 ticks");

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.party_state_valid = 1;
    profile.champion_count = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 50;
    profile.party_state.Champions[0].MaximumHealth = 50;
    profile.party_state.Champions[0].PoisonDose = 100;
    profile.party_state.Champions[0].PoisonEventCount = 1;
    profile.party_state.Champions[0].MaximumDamageReceived = 42u;
    profile.party_state.Champions[0].DirectionMaximumDamageReceived = 3u;
    queue_square_event(
        &profile,
        DM1_EVENT_POISON_CHAMPION,
        5,
        1,
        2);
    {
        int index = find_queued_event_type(&profile, DM1_EVENT_POISON_CHAMPION);
        if (index >= 0) {
            profile.timeline_queue.events[index].priority = 0;
            profile.timeline_queue.events[index].b_mapX = 0;
            profile.timeline_queue.events[index].b_mapY = 5;
        }
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C75 poison event dispatches on the current tick");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 49,
          "C75 poison tick applies max(1, Attack >> 6) damage");
    CHECK(profile.party_state.Champions[0].MaximumDamageReceived == 0u &&
              profile.party_state.Champions[0].DirectionMaximumDamageReceived == 3u,
          "F0320 leaves the poison direction alone and F0390 clears the old maximum");
    CHECK(profile.party_state.Champions[0].PoisonDose == 105,
          "C75 poison tick accumulates the carried attack into poison dose");
    CHECK(profile.party_state.Champions[0].PoisonEventCount == 1u &&
              find_queued_event_type(&profile, DM1_EVENT_POISON_CHAMPION) >= 0,
          "C75 decrements the consumed event then reschedules Attack-1");

    {
        int next_poison = find_queued_event_type(&profile, DM1_EVENT_POISON_CHAMPION);
        CHECK(next_poison >= 0, "lethal C75 fixture has a continuation");
        if (next_poison >= 0) {
            profile.party_state.Champions[0].CurrentHealth = 1;
            profile.timeline_queue.events[next_poison].map_time =
                DM1_MAP_TIME_MAKE(profile.current_level, profile.game_time);
            (void)dm1v1_event_fix_existing_placement(&profile.timeline_queue, next_poison);
            CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                      profile.party_state.Champions[0].CurrentHealth == 0 &&
                      profile.party_state.Champions[0].PoisonEventCount == 0u &&
                      find_queued_event_type(&profile, DM1_EVENT_POISON_CHAMPION) < 0,
                  "F0320 kills after C75 reschedules and F0319 removes poison timers");
        }
    }
}

static int test_csb_giggler_group_slot_chain_contains(const uint8_t *raw,
                                                      uint16_t wanted_thing)
{
    uint16_t thing = test_get_le16(raw, 84);
    int guard;

    for (guard = 0; guard < 4 && thing != 0xfffeu && thing != 0xffffu;
         ++guard) {
        int type = (int)((thing & 0x3c00u) >> 10);
        int index = (int)(thing & 0x03ffu);

        if ((thing & 0x3fffu) == wanted_thing) return 1;
        if (type != 5 || index < 0 || index >= 2) break;
        thing = test_get_le16(raw, 98 + index * 4);
    }
    return 0;
}

/* TIMELINE.C F0253 routes quiver ammunition through F0300/F0301.
 * A cursed weapon gives -3 Luck in both slots, but both calls still
 * mark statistics and panel state for redraw. */
static void test_csb_f0253_refill_cursed_modifiers(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    CSB_V1_Champion *c;
    uint8_t raw[160];
    int source_slot = -1;
    uint16_t thing = (THING_TYPE_WEAPON << 10) | 1, out = THING_NONE;
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.thing_data_bases[THING_TYPE_WEAPON] = 100;
    d.thing_type_counts[THING_TYPE_WEAPON] = 2;
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, 25u); /* bow */
    test_put_le16(raw, 104, THING_ENDOFLIST);
    test_put_le16(raw, 106, 27u | 0x0100u); /* cursed arrow */
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 1;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = 100;
    c->Load = 50;
    c->Attributes = 0;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    for (int i = CSB_V1_STAT_MIN; i <= CSB_V1_STAT_MAX; ++i)
        c->Statistics[CSB_V1_STAT_LUCK][i] = 50;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_WEAPON << 10;
    c->Slots[12] = thing;
    CHECK(csb_v1_runtime_refill_ready_hand_after_shoot(&p, 0, &source_slot, &out) &&
          source_slot == 12 && out == thing &&
          c->Slots[12] == THING_NONE && c->Slots[CSB_V1_SLOT_READY_HAND] == thing,
          "F0253 moves the cursed quiver weapon to the ready hand");
    CHECK(c->Load == 50 && c->Statistics[CSB_V1_STAT_LUCK][CSB_V1_STAT_CUR] == 50 &&
          (c->Attributes & 0x0b00u) == 0x0b00u,
          "F0300/F0301 preserve net Luck and load while marking F0299 redraws");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

/* CHAMPION.C F0302 delegates the old and new possessions to
 * F0300/F0301. Exercise both directions with original subtype words. */
static void test_csb_f0302_chest_load(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[160];
    uint16_t chest = THING_TYPE_CONTAINER << 10;
    uint16_t scroll = THING_TYPE_SCROLL << 10;
    uint16_t slots[8];
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.thing_data_bases[THING_TYPE_CONTAINER] = 100;
    d.thing_type_counts[THING_TYPE_CONTAINER] = 1;
    d.thing_data_bases[THING_TYPE_SCROLL] = 112;
    d.thing_type_counts[THING_TYPE_SCROLL] = 1;
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, THING_ENDOFLIST);
    test_put_le16(raw, 112, THING_ENDOFLIST);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 2;
    p.party_state.Champions[0].Load = 50;
    p.party_state.Champions[1].Load = 75;
    for (int i = 0; i < 8; ++i) slots[i] = THING_NONE;
    slots[3] = scroll;
    CHECK(csb_v1_runtime_exchange_chest_slots_f0302(
              &p, 0, chest, slots, THING_NONE, scroll) &&
          p.party_state.Champions[0].Load == 51 &&
          p.party_state.Champions[1].Load == 75 &&
          (p.party_state.Champions[0].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_LOAD) &&
          test_get_le16(raw, 102) == scroll,
          "F0301 charges chest insertion to inventory champion");
    slots[3] = THING_NONE;
    CHECK(csb_v1_runtime_exchange_chest_slots_f0302(
              &p, 0, chest, slots, scroll, THING_NONE) &&
          p.party_state.Champions[0].Load == 50 &&
          test_get_le16(raw, 102) == THING_ENDOFLIST,
          "F0300 removes chest-slot weight from inventory champion");
    CHECK(!csb_v1_runtime_exchange_chest_slots_f0302(
              &p, 2, chest, slots, scroll, THING_NONE) &&
          p.party_state.Champions[0].Load == 50,
          "Invalid chest owner cannot change load");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0302_equipment_modifiers(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    CSB_V1_Champion *c;
    uint8_t raw[160];
    uint16_t staff = THING_TYPE_WEAPON << 10;
    uint16_t moonstone = THING_TYPE_JUNK << 10;
    uint16_t illum = (THING_TYPE_JUNK << 10) | 1;
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.thing_data_bases[THING_TYPE_WEAPON] = 100;
    d.thing_type_counts[THING_TYPE_WEAPON] = 1;
    d.thing_data_bases[THING_TYPE_JUNK] = 108;
    d.thing_type_counts[THING_TYPE_JUNK] = 2;
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, 34u); /* C058 staff */
    test_put_le16(raw, 108, THING_ENDOFLIST);
    test_put_le16(raw, 110, 39u); /* C122 Moonstone */
    test_put_le16(raw, 112, THING_ENDOFLIST);
    test_put_le16(raw, 114, 3u); /* C012 Illumulet */
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 1;
    c = &p.party_state.Champions[0];
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    p.current_level = 0;
    d.map_difficulty[0] = 1;
    p.dungeon_view_palette_index = 5;
    c->MaximumMana = 10;
    c->Load = 0;
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, staff) &&
          c->MaximumMana == 12 && c->Load > 0 &&
          (c->Attributes & 0x8300u) == 0x8300u,
          "F0301 adds staff weight, mana and action-hand flags");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, THING_NONE) &&
          c->MaximumMana == 10 && c->Load == 0,
          "F0300 removes the staff's weight and mana");
    /* CHAMPION.C F0299: C066 Sceptre of Lyf grants five mana.
     * This is the last entry in the inclusive C058..C066 range. */
    test_put_le16(raw, 102, 42u);
    CHECK(csb_v1_runtime_object_icon_index(&p, staff) == 66 &&
          csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, staff) &&
          c->MaximumMana == 15,
          "F0301 grants the C066 Sceptre of Lyf five maximum mana");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, THING_NONE) &&
          c->MaximumMana == 10 && c->Load == 0,
          "F0300 removes the Sceptre's five mana and weight");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_NECK, moonstone) &&
          c->MaximumMana == 13,
          "F0301 grants Moonstone mana only in the neck slot");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(&p, 0, CSB_V1_SLOT_NECK, illum) &&
          c->MaximumMana == 10 && p.party_state.MagicalLightAmount == 12 &&
          (test_get_le16(raw, 114) & 0xc000u) == 0x4000u,
          "F0300/F0301 swap neck modifiers and activate the Illumulet");
    CHECK(p.dungeon_view_palette_index == 4,
          "F0301 Illumulet immediately refreshes F0337 palette");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_NECK, THING_NONE) &&
          p.party_state.MagicalLightAmount == 0 &&
          (test_get_le16(raw, 114) & 0xc000u) == 0 && c->Load == 0,
          "F0300 removes Illumulet light, charge and weight");
    CHECK(p.dungeon_view_palette_index == 5,
          "F0300 Illumulet removal immediately restores F0337 palette");
    test_put_le16(raw, 102, 0x0c02u); /* C004 torch, charge 3 */
    CHECK(csb_v1_runtime_object_icon_index(&p, staff) == 4 &&
          csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_READY_HAND, staff) &&
          p.dungeon_view_palette_index == 4,
          "F0301 lighting a held torch immediately refreshes F0337");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_READY_HAND, THING_NONE) &&
          p.dungeon_view_palette_index == 5,
          "F0300 removing a held torch immediately refreshes F0337");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_c11_quiver_weapon_slot_modifiers(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_Champion *c;
    int i;
    const uint16_t staff = (uint16_t)(THING_TYPE_WEAPON << 10);
    make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 0);
    dm1v1_event_queue_init(&p.timeline_queue, 0);
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 98;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    test_put_le16(raw, 98, THING_ENDOFLIST);
    test_put_le16(raw, 100, 34u); /* C058 staff: +2 maximum mana in C01. */
    c = &p.party_state.Champions[0];
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    c->Slots[12] = staff;
    c->MaximumMana = 10;
    c->Attributes = 0;
    c->EnableActionEventIndex = -1;
    c->ActionIndex = DM1_ACTION_PUNCH;
    CHECK(csb_v1_runtime_object_icon_index(&p, staff) == 58,
          "C11 quiver fixture is source C058 staff");
    CHECK(csb_v1_runtime_schedule_enable_action_pc34(&p, 0, 1) &&
          csb_v1_runtime_mark_enable_action_slot_pc34(&p, 0, 2),
          "C11 schedules action-hand refill");
    CHECK(csb_v1_runtime_tick_v1(&p) && csb_v1_runtime_tick_v1(&p) &&
          c->Slots[12] == THING_NONE &&
          c->Slots[CSB_V1_SLOT_ACTION_HAND] == staff,
          "F0259 moves source C058 from quiver to action hand");
    CHECK(c->MaximumMana == 12,
          "F0301 applies C058 action-hand maximum mana modifier");
    CHECK((c->Attributes & 0x8b00u) == 0x8b00u,
          "F0301 marks load, action hand, panel and statistics");
}

/* CHAMPION.C F0300/F0301 clear G0506 via F0388 only for the
 * acting champion's action hand, on both removal and insertion. */
static void test_csb_f0300_f0301_acting_champion(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    CSB_V1_Champion *c;
    uint8_t raw[160];
    uint16_t weapon = THING_TYPE_WEAPON << 10;
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.thing_data_bases[THING_TYPE_WEAPON] = 100;
    d.thing_type_counts[THING_TYPE_WEAPON] = 1;
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, 34u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 2;
    c = &p.party_state.Champions[0];
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    p.acting_champion_ordinal = 1;
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_READY_HAND, weapon) &&
          p.acting_champion_ordinal == 1 &&
          !csb_v1_runtime_take_f0388_clear_acting(&p),
          "F0301 ready hand preserves the acting champion");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_READY_HAND, THING_NONE) &&
          csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, weapon) &&
          p.acting_champion_ordinal == 0 &&
          csb_v1_runtime_take_f0388_clear_acting(&p),
          "F0301 action hand clears the acting champion via F0388");
    p.acting_champion_ordinal = 2;
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, THING_NONE) &&
          p.acting_champion_ordinal == 2 &&
          !csb_v1_runtime_take_f0388_clear_acting(&p),
          "F0300 another champion's action hand preserves G0506");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, weapon),
          "F0301 restore action hand for removal");
    p.acting_champion_ordinal = 1;
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              &p, 0, CSB_V1_SLOT_ACTION_HAND, THING_NONE) &&
          p.acting_champion_ordinal == 0 &&
          csb_v1_runtime_take_f0388_clear_acting(&p),
          "F0300 action hand clears the acting champion via F0388");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0300_hand_object_state(void)
{
    static const struct { int type; uint16_t before, after; int icon; } cases[] = {
        { THING_TYPE_SCROLL, 0x0037u, 0x0437u, 30 },
        { THING_TYPE_WEAPON, 0x8c02u, 0x0c02u, 5 }
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[160];
        CSB_V1_Champion *c;
        uint16_t thing = (uint16_t)(cases[i].type << 10);
        int projectile = -1;
        make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 0);
        dm1v1_event_queue_init(&p.timeline_queue, 0);
        dungeon.thing_data_bases[cases[i].type] = 98;
        dungeon.thing_type_counts[cases[i].type] = 1;
        test_put_le16(raw, 98, THING_ENDOFLIST);
        test_put_le16(raw, 100, cases[i].before);
        c = &p.party_state.Champions[0];
        c->Slots[CSB_V1_SLOT_ACTION_HAND] = thing;
        c->Load = (uint16_t)csb_v1_runtime_get_object_weight_pc34_compat(&p, thing);
        CHECK(csb_v1_runtime_object_icon_index(&p, thing) == cases[i].icon,
              "F0300 fixture has source open scroll or lit torch");
        dungeon.map_difficulty[0] = 1;
        p.dungeon_view_palette_index = 4;
        p.acting_champion_ordinal = 1;
        CHECK(csb_v1_runtime_throw_action_hand(&p, 0, &projectile) && projectile >= 0,
              "F0328 removes the object through the action-hand path");
        CHECK(p.acting_champion_ordinal == 0 &&
              csb_v1_runtime_take_f0388_clear_acting(&p),
              "F0328 uses F0300 to clear the acting champion");
        if (cases[i].type == THING_TYPE_WEAPON)
            CHECK(p.dungeon_view_palette_index == 5,
                  "F0328 F0300 refreshes F0337 after extinguishing the held torch");
        CHECK(test_get_le16(raw, 100) == cases[i].after,
              "F0300 closes scroll or extinguishes torch preserving payload");
    }
}

static void test_csb_f0321_psychic_source_factor(void)
{
    struct CombatantChampionSnapshot_Compat defender;
    struct RngState_Compat rng;
    int legacy = -1;
    memset(&defender, 0, sizeof(defender));
    defender.statisticWisdom = 30;
    F0730_COMBAT_RngInit_Compat(&rng, 123u);
    CHECK(csb_v1_runtime_f0321_psychic_damage_pc34(64, 30) == 85 &&
          csb_v1_runtime_f0321_psychic_damage_pc34(100, 114) == 1 &&
          csb_v1_runtime_f0321_psychic_damage_pc34(100, 115) == 0 &&
          csb_v1_runtime_f0321_psychic_damage_pc34(0, 30) == 0,
          "CSB F0321 C6 uses the direct 115-Wisdom scale");
    CHECK(F0739b_COMBAT_ScaleChampionDamageF0321Rng_Compat(
              COMBAT_ATTACK_PSYCHIC, 64, 0, &defender, &rng, &legacy, NULL) &&
          legacy == 70,
          "legacy shared psychic policy remains unchanged");
}

static void test_csb_f0321_elemental_slot_order(void)
{
    CSB_V1_RuntimeProfile profile;
    struct CombatantChampionSnapshot_Compat defender;
    struct RngState_Compat rng, expected;
    int damage, calls;
    memset(&profile, 0, sizeof(profile));
    memset(&defender, 0, sizeof(defender));
    profile.party_state.ChampionCount = 1;
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        profile.party_state.Champions[0].Slots[i] = THING_NONE;
    defender.statisticVitality = 32;
    defender.statisticAntimagic = 30;
    defender.statisticAntifire = 30;
    defender.partyShieldDefense = 100;
    defender.separateBodyShield = 1;
    defender.bodyShieldDefense = 80;
    defender.wounds = 1 << 2;
    for (int type = COMBAT_ATTACK_FIRE; type <= COMBAT_ATTACK_MAGIC;
         type += COMBAT_ATTACK_MAGIC - COMBAT_ATTACK_FIRE) {
        F0730_COMBAT_RngInit_Compat(&rng, 123u);
        expected = rng;
        (void)F0732_COMBAT_RngRandom_Compat(&expected, 5);
        (void)F0732_COMBAT_RngRandom_Compat(&expected, 5);
        (void)F0732_COMBAT_RngRandom_Compat(&expected, 4);
        damage = calls = -1;
        CHECK(csb_v1_runtime_scale_champion_damage_f0321(
                  &profile, 0, type, 40, (1 << 0) | (1 << 2),
                  &defender, &rng, &damage, &calls) &&
              damage == 0 && calls == 3 && rng.seed == expected.seed,
              "F0321 consumes slot and wound RNG before an elemental shield cancels damage");
    }
    defender.partyShieldDefense = 0;
    F0730_COMBAT_RngInit_Compat(&rng, 123u);
    CHECK(csb_v1_runtime_scale_champion_damage_f0321(
              &profile, 0, COMBAT_ATTACK_MAGIC, 64, 1, &defender,
              &rng, &damage, &calls) && damage == 70 && calls == 1,
          "F0321 magic consumes armor RNG but bypasses armor damage scaling");
}

static void test_csb_f0328_removes_action_hand_modifiers(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_Champion *c;
    int projectile = -1;
    const uint16_t staff = (uint16_t)(THING_TYPE_WEAPON << 10);
    make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 0);
    dm1v1_event_queue_init(&p.timeline_queue, 0);
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 98;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    test_put_le16(raw, 98, THING_ENDOFLIST);
    test_put_le16(raw, 100, 34u); /* C058 staff grants +2 maximum mana. */
    c = &p.party_state.Champions[0];
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = staff;
    c->MaximumMana = 12;
    c->Load = (uint16_t)csb_v1_runtime_get_object_weight_pc34_compat(&p, staff);
    c->Attributes = 0;
    CHECK(csb_v1_runtime_object_icon_index(&p, staff) == 58 && c->Load > 0,
          "F0328 fixture owns a weighted C058 action-hand staff");
    CHECK(csb_v1_runtime_throw_action_hand(&p, 0, &projectile) && projectile >= 0,
          "F0328 throws the source action-hand staff");
    CHECK(c->Slots[CSB_V1_SLOT_ACTION_HAND] == THING_NONE &&
          c->MaximumMana == 10 && c->Load == 0,
          "F0300 removes the staff's mana bonus and weight");
    CHECK((c->Attributes & 0x8b00u) == 0x8b00u,
          "F0300 marks action hand, load, panel and statistics");
}

static void test_c38_giggler_flee_duration(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[160];
    unsigned i;
    int found = 0;
    for (i = 0; i < 512u && !found; ++i) {
        unsigned j;
        make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), i);
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = i * 2654435761u;
        (void)csb_v1_runtime_tick_v1(&p);
        if ((test_get_le16(raw, 96) & 15u) != 5u) continue;
        found = 1;
        CHECK(count_queued_event_type(&p, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0,
              "F0193 does not schedule C37 for the fear duration");
        CHECK(count_queued_event_type(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1,
              "F0209 retains its next creature behavior event");
        for (j = 0; j < p.active_group_state_count; ++j)
            if (p.active_group_state[j].valid &&
                p.active_group_state[j].group_thing == (4u << 10)) break;
        CHECK(j < p.active_group_state_count &&
              p.active_group_state[j].delay_fleeing_from_target >= 20u &&
              p.active_group_state[j].delay_fleeing_from_target <= 83u,
              "F0193 stores the fear duration in the active group");
    }
    CHECK(found, "C38 reaches a source flee decision");
}


static void test_c38_giggler_f0308_luck(void)
{
    static const struct { int variant; uint32_t seed; int expected; } cases[] = {
        { CSB_V1_VARIANT_AMIGA31_EN, 0u, 34 },
        { CSB_V1_VARIANT_AMIGA35_EN, 0u, 34 },
        { CSB_V1_VARIANT_FMTOWNS_EN, 2654435761u, 38 },
        { CSB_V1_VARIANT_FMTOWNS_JA, 2654435761u, 38 }
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint8_t raw[160];
        uint16_t *luck;
        make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 0);
        p.variant_id = (CSB_V1_VariantId)cases[i].variant;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = cases[i].seed;
        luck = p.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK];
        luck[CSB_V1_STAT_MIN] = 1;
        luck[CSB_V1_STAT_MAX] = 100;
        (void)csb_v1_runtime_tick_v1(&p);
        /* F0311's platform-specific bound order precedes F0193's
         * F0308 checks. F31 uses the undoubled Luck bound (CHAMPION.C
         * F0308 MEDIA029), yielding four failed checks and Luck 38;
         * A31/A35 use the doubled MEDIA722 bound. */
        CHECK(luck[CSB_V1_STAT_CUR] == cases[i].expected,
              "F0193 checks F0308 before each theft using the native luck range");
    }
}
static void test_c38_giggler_action_hand_state(void)
{
    static const struct { int type, slot; uint16_t before, after; } cases[] = {
        { THING_TYPE_SCROLL, CSB_V1_SLOT_ACTION_HAND, 0x0037u, 0x0437u },
        { THING_TYPE_WEAPON, CSB_V1_SLOT_ACTION_HAND, 0x8c02u, 0x0c02u },
        { THING_TYPE_SCROLL, CSB_V1_SLOT_READY_HAND, 0x0037u, 0x0037u },
        { THING_TYPE_WEAPON, CSB_V1_SLOT_READY_HAND, 0x8c02u, 0x0c02u }
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[160];
        uint16_t thing = (uint16_t)(cases[i].type << 10);
        unsigned tick;
        int found = 0;
        for (tick = 0; tick < 512u && !found; ++tick) {
            CSB_V1_Champion *c;
            int slot;
            make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), tick);
            dungeon.thing_data_bases[cases[i].type] = 98;
            dungeon.thing_type_counts[cases[i].type] = 1;
            test_put_le16(raw, 98, THING_ENDOFLIST);
            test_put_le16(raw, 100, cases[i].before);
            c = &p.party_state.Champions[0];
            for (slot = 0; slot < CSB_V1_SLOT_COUNT; ++slot) c->Slots[slot] = THING_NONE;
            c->Slots[cases[i].slot] = thing;
            c->Attributes = 0;
            p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
            p.csbwin_random_seed_valid = 1;
            p.csbwin_random_seed = tick * 2654435761u;
            p.acting_champion_ordinal = 1;
            p.f0388_clear_acting_pending = 0;
            (void)csb_v1_runtime_tick_v1(&p);
            if (c->Slots[cases[i].slot] == THING_NONE) {
                found = 1;
                CHECK(test_get_le16(raw, 100) == cases[i].after,
                      "F0300 stolen action-hand object changes state");
                if (cases[i].slot == CSB_V1_SLOT_ACTION_HAND) {
                    CHECK((c->Attributes & 0x8000u) != 0,
                          "F0300 marks stolen action hand");
                    CHECK(p.acting_champion_ordinal == 0 &&
                          csb_v1_runtime_take_f0388_clear_acting(&p),
                          "F0300 clears the acting champion via F0388");
                } else {
                    CHECK(p.acting_champion_ordinal == 1,
                          "F0300 ready-hand removal preserves acting champion");
                }
            }
        }
        CHECK(found, "C38 steals the source action-hand object");
    }
}

static void test_c38_giggler_stolen_neck_charge(void)
{
    static const struct { unsigned subtype, icon; int light; } cases[] = {
        {2, 11, 30}, {3, 13, 18}
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[160];
        uint16_t thing = (uint16_t)(THING_TYPE_JUNK << 10);
        unsigned tick;
        int found = 0;
        for (tick = 0; tick < 512u && !found; ++tick) {
            CSB_V1_Champion *c;
            int slot;
            make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), tick);
            dungeon.thing_data_bases[THING_TYPE_JUNK] = 98;
            dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
            test_put_le16(raw, 98, THING_ENDOFLIST);
            test_put_le16(raw, 100, (uint16_t)(0x4000u | cases[i].subtype));
            c = &p.party_state.Champions[0];
            for (slot = 0; slot < CSB_V1_SLOT_COUNT; ++slot) c->Slots[slot] = THING_NONE;
            c->Slots[CSB_V1_SLOT_NECK] = thing;
            p.party_state.MagicalLightAmount = 30;
            p.current_level = 0;
            dungeon.map_difficulty[0] = 1;
            p.dungeon_view_palette_index = 3;
            if (csb_v1_runtime_object_icon_index(&p, thing) != (int)cases[i].icon) break;
            (void)csb_v1_runtime_tick_v1(&p);
            if (c->Slots[CSB_V1_SLOT_NECK] == THING_NONE) {
                found = 1;
                CHECK(test_get_le16(raw, 100) == cases[i].subtype,
                      "F0300 stolen neck item loses its charge");
                CHECK(p.party_state.MagicalLightAmount == cases[i].light,
                      "F0300 removes only the illumulet's power-2 light");
                CHECK(p.dungeon_view_palette_index == (i == 0 ? 3 : 4),
                      "F0300 stolen Illumulet immediately refreshes F0337");
            }
        }
        CHECK(found, "C38 steals the charged source neck item");
    }
}

/* GROUP.C F0200 MEDIA020 (S20/S21) clamps sight to at least 1,
 * and has no MEDIA720 distance-jitter draws. */
static void test_csb_f0200_atari_adjacent_sight(void)
{
    int attacks = 0, mismatches = 0;
    for (unsigned tick = 0; tick < 32; ++tick) {
        uint32_t seeds[2];
        for (int light = 0; light < 2; ++light) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData d;
            uint8_t raw[160];
            make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), tick);
            raw[86] = 5; /* Ruster, sight range 2. */
            p.variant_id = CSB_V1_VARIANT_ST21_EN;
            p.dungeon_view_palette_index = light ? 5 : 0;
            (void)csb_v1_runtime_tick_v1(&p);
            if (p.csbwin_last_monster_attack_time == p.game_time - 1u) ++attacks;
            seeds[light] = p.csbwin_random_seed;
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
        if (seeds[0] != seeds[1]) ++mismatches;
    }
    CHECK(attacks > 0, "Atari F0200 fixture reaches a creature attack");
    CHECK(mismatches == 0, "Atari adjacent sight has no darkness jitter draws");
}

/* MEDIA020 rejects an invisible party before checking adjacent
 * awareness, even when the creature is facing the party. */
static void test_csb_f0200_atari_invisible_adjacent(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J
    };
    int visible_attacks = 0, invisible_attacks = 0;
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (unsigned tick = 0; tick < 16; ++tick) {
            for (int invisible = 0; invisible < 2; ++invisible) {
                CSB_V1_RuntimeProfile p;
                CSB_V1_DungeonData d;
                uint8_t raw[160];
                make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), tick);
                raw[86] = 5; /* Ruster, no SEE_INVISIBLE. */
                p.variant_id = variants[v];
                p.csbwin_character_tail_invisible = invisible ? 1u : 0u;
                p.csbwin_last_monster_attack_time = UINT32_MAX;
                (void)csb_v1_runtime_tick_v1(&p);
                if (p.csbwin_last_monster_attack_time != UINT32_MAX) {
                    if (invisible) ++invisible_attacks;
                    else ++visible_attacks;
                }
                p.dungeon_handle = NULL;
                csb_v1_runtime_cleanup(&p);
            }
        }
    }
    CHECK(visible_attacks > 0, "F0200 visible control reaches attack");
    CHECK(invisible_attacks == 0, "MEDIA020 rejects adjacent invisible party");
}

/* PROJEXPL.C F0230 MEDIA670 (F31): the hit threshold always
 * includes DungeonViewPaletteIndex << 1, even for night-vision creatures. */
static void test_csb_f0230_f31_night_vision_palette(void)
{
    int different = 0;
    for (unsigned tick = 0; tick < 64; ++tick) {
        uint32_t final_seed[2];
        for (int light = 0; light < 2; ++light) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData d;
            uint8_t raw[160];
            make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), tick);
            raw[86] = 10; /* C10 has NIGHT_VISION and makes melee attacks. */
            for (int j = 0; j < 3; ++j)
                p.party_state.Champions[0].Statistics[CSB_V1_STAT_DEX][j] = 80;
            p.variant_id = CSB_V1_VARIANT_FMTOWNS_EN;
            p.dungeon_view_palette_index = light ? 5 : 0;
            (void)csb_v1_runtime_tick_v1(&p);
            final_seed[light] = p.csbwin_random_seed;
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
        if (final_seed[0] != final_seed[1]) ++different;
    }
    CHECK(different > 0, "F31 F0230 palette affects night-vision melee");
}

/* GROUP.C F0193: MEDIA015 (S20/S21/F20E/J) uses the zero-initialized
 * local G0394 array, so all eight entries select C00 (ready hand). */
static void test_csb_f0193_media015_steals_ready_hand(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J
    };
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        int stolen = 0;
        for (unsigned tick = 0; tick < 64; ++tick) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData d;
            uint8_t raw[160];
            CSB_V1_Champion *c;
            make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), tick);
            p.variant_id = variants[v];
            c = &p.party_state.Champions[0];
            for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
            c->Slots[0] = (uint16_t)(5u << 10);
            c->Slots[10] = (uint16_t)((5u << 10) | 1u);
            c->Load = 2;
            (void)csb_v1_runtime_tick_v1(&p);
            CHECK(c->Slots[10] == (uint16_t)((5u << 10) | 1u),
                  "MEDIA015 F0193 leaves neck untouched");
            if (c->Slots[0] == THING_NONE) ++stolen;
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
        CHECK(stolen > 0, "MEDIA015 F0193 can steal from ready hand");
    }
}

static void test_c38_giggler_steals_hand_slots_into_group_slot_chain(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    const uint16_t pouch_thing = (uint16_t)(5u << 10);
    const uint16_t neck_thing = (uint16_t)((5u << 10) | 1u);
    int found = 0;
    uint32_t found_time = 0;
    uint32_t t;

    printf("\n-- CSB C38 Giggler source-slot theft --\n");

    for (t = 0; t < 512u && !found; ++t) {
        make_c38_giggler_steal_fixture(
            &profile,
            &dungeon,
            raw,
            sizeof(raw),
            t);
        (void)csb_v1_runtime_tick_v1(&profile);
        if (profile.party_state.Champions[0].Slots[11] == 0xffffu &&
            profile.party_state.Champions[0].Slots[10] == 0xffffu &&
            test_csb_giggler_group_slot_chain_contains(raw, pouch_thing) &&
            test_csb_giggler_group_slot_chain_contains(raw, neck_thing)) {
            found = 1;
            found_time = t;
        }
    }

    CHECK(found,
          "C38 Giggler fixture finds a deterministic seed that steals both source-table slots");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500,
          "C38 Giggler theft does not also apply normal melee damage");
    CHECK(test_get_le16(raw, 84) != 0xfffeu &&
              test_get_le16(raw, 84) != 0xffffu,
          "C38 Giggler theft writes a carried object into GROUP.Slot");
    CHECK(test_csb_giggler_group_slot_chain_contains(raw, pouch_thing) &&
              test_csb_giggler_group_slot_chain_contains(raw, neck_thing),
          "C38 Giggler theft links both stolen slot objects into the group slot chain");
    CHECK(profile.party_state.Champions[0].Load == 0,
          "C38 Giggler theft subtracts both source object weights");
    CHECK((profile.party_state.Champions[0].Attributes &
               CSB_V1_CHAMPION_ATTRIBUTE_LOAD) != 0,
          "C38 Giggler theft marks champion load for redraw");
    CHECK(found_time < 512u,
          "C38 Giggler theft search stays within the bounded regression window");
}

static void test_c38_giggler_removes_equipped_object_modifiers(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    uint32_t t;
    int found = 0;
    int i;

    printf("\n-- CSB C38 Giggler removes source slot modifiers --\n");
    for (t = 0; t < 512u && !found; ++t) {
        make_c38_giggler_steal_fixture(&profile, &dungeon, raw, sizeof(raw), t);
        /* F0141/F0033: junk subtype 39 is C122 Moonstone, subtype 46
         * is C137 Rabbit's Foot. Neck grants +3 mana, foot +10 luck. */
        dungeon.thing_data_bases[10] = 98;
        dungeon.thing_type_counts[10] = 2;
        profile.party_state.Champions[0].Slots[11] = (uint16_t)(10u << 10);
        profile.party_state.Champions[0].Slots[10] = (uint16_t)((10u << 10) | 1u);
        test_put_le16(raw, 100, 46u);
        test_put_le16(raw, 104, 39u);
        profile.party_state.Champions[0].MaximumMana = 13;
        for (i = CSB_V1_STAT_MIN; i <= CSB_V1_STAT_MAX; ++i)
            profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][i] = 40;
        profile.party_state.Champions[0].Load = 100;
        CHECK(csb_v1_runtime_object_icon_index(&profile, (10u << 10) | 1u) == 122 &&
              csb_v1_runtime_object_icon_index(&profile, 10u << 10) == 137,
              "C38 fixture uses source Moonstone and Rabbit's Foot icons");
        (void)csb_v1_runtime_tick_v1(&profile);
        found = profile.party_state.Champions[0].Slots[10] == 0xffffu &&
                profile.party_state.Champions[0].Slots[11] == 0xffffu;
    }
    CHECK(found, "C38 Giggler steals both modifier-bearing objects");
    CHECK(profile.party_state.Champions[0].MaximumMana == 10,
          "C38 stolen neck Moonstone removes its maximum mana bonus");
    for (i = CSB_V1_STAT_MIN; i <= CSB_V1_STAT_MAX; ++i)
        CHECK(profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK][i] == 30,
              "C38 stolen Rabbit's Foot removes luck from each statistic value");
    CHECK((profile.party_state.Champions[0].Attributes & 0x0900u) == 0x0900u,
          "C38 stolen modifiers mark panel and statistics for redraw");
}

static void test_c38_poison_uses_vitality(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    unsigned int seed;
    int found = 0, index;
    for (seed = 0; seed < 2048u && !found; ++seed) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u + seed);
        profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
        raw[86] = 13u; /* Source Couatl: PoisonAttack=100. */
        profile.party_state.Champions[0]
            .Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] = 100;
        profile.csbwin_random_seed = test_c38_seed_before_f0228(12u) + seed;
        (void)csb_v1_runtime_tick_v1(&profile);
        for (index = 0; index < DM1_EVENT_MAX_COUNT; ++index) {
            if (!profile.csbwin_poison_event_attack_valid[index]) continue;
            found = 1;
            CHECK(profile.csbwin_poison_event_attack[index] == 53u,
                  "F0230 adjusts poison 100 by Vitality 100 before F0322 queues 53");
            break;
        }
    }
    CHECK(found, "Couatl source attack reaches the poison postlude");
}

static void test_c38_red_dragon_launches_source_projectile(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 source monster projectile --\n");

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(8u); /* M003 yields 1 after F0228. */
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 red-dragon failed range roll dispatches through approach");
    CHECK(profile.projectiles.count == 0 &&
              (test_get_le16(raw, 96) & 0x000Fu) == 7u &&
              find_queued_group_boundary(&profile) >= 0 &&
              profile.party_state.Champions[0].CurrentHealth == 500,
          "failed C38 M003 roll runs toward the party without damage");

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(12u); /* M003 passes; adjacent F0207 M005 fails after F0228. */
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "adjacent Red Dragon source-selects melee when F0207 M005 fails");
    CHECK(profile.projectiles.count == 0 &&
              profile.csbwin_last_monster_attack_time + 1u == profile.game_time,
          "adjacent F0207 M005 failure falls through to the melee path");
    {
        unsigned int indicator =
            (unsigned int)(501 - profile.party_state.Champions[0].CurrentHealth);
        CHECK(profile.party_state.Champions[0].MaximumDamageReceived == 0u &&
                  profile.party_state.Champions[0].DirectionMaximumDamageReceived == 0u,
              "F0207 records melee direction before F0390 consumes the maximum");
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = test_c38_seed_before_f0228(12u);
        profile.party_state.Champions[0].MaximumDamageReceived = (uint16_t)indicator;
        profile.party_state.Champions[0].DirectionMaximumDamageReceived = 3u;
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.party_state.Champions[0].MaximumDamageReceived == 0u &&
                  profile.party_state.Champions[0].DirectionMaximumDamageReceived == 3u,
              "equal F0207 damage retains direction before F0390 clears the maximum");
    }

    {
        unsigned int seed;
        int found_miss = 0;
        for (seed = 0; seed < 256u && !found_miss; ++seed) {
            make_c38_giggler_steal_fixture(
                &profile, &dungeon, raw, sizeof(raw), 41u + seed);
            profile.variant_id = CSB_V1_VARIANT_ST21_EN;
            raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
            profile.party_state.Champions[0].SkillExperienceValid = 1u;
            profile.party_state.Champions[0].SkillExperience[0] = 1000000u;
            profile.party_state.Champions[0].SkillExperience[7] = 1000000u;
            profile.csbwin_random_seed_valid = 1;
            profile.csbwin_random_seed = test_c38_seed_before_f0228(12u);
            profile.csbwin_party_sleeping = 1;
            profile.input_command_queue.count = 1;
            profile.input_command_queue.commands[0].command = DM1_V1_COMMAND_TURN_RIGHT;
            profile.csbwin_last_monster_attack_time = UINT32_MAX;
            (void)csb_v1_runtime_tick_v1(&profile);
            found_miss = profile.csbwin_last_monster_attack_time == profile.game_time - 1u &&
                profile.projectiles.count == 0 &&
                profile.party_state.Champions[0].CurrentHealth == 500 &&
                profile.party_state.Champions[0].MaximumDamageReceived == 0u &&
                profile.party_state.Champions[0].DirectionMaximumDamageReceived == 0u;
        }
        CHECK(found_miss && !profile.csbwin_party_sleeping &&
                  profile.input_command_queue.count == 0,
              "F0230 wakes and discards stale ST input even when melee misses");
    }

    {
        unsigned int seed;
        int found_miss = 0;
        for (seed = 0; seed < 256u && !found_miss; ++seed) {
            make_c38_giggler_steal_fixture(
                &profile, &dungeon, raw, sizeof(raw), 41u + seed);
            profile.variant_id = CSB_V1_VARIANT_ST21_EN;
            raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
            profile.party_state.Champions[0].SkillExperienceValid = 1u;
            profile.party_state.Champions[0].SkillExperience[0] = 1000000u;
            profile.party_state.Champions[0].SkillExperience[7] = 1000000u;
            profile.csbwin_random_seed_valid = 1;
            profile.csbwin_random_seed = test_c38_seed_before_f0228(12u);
            (void)csb_v1_runtime_tick_v1(&profile);
            found_miss = profile.party_state.Champions[0].CurrentHealth == 500 &&
                profile.party_state.Champions[0].MaximumDamageReceived == 0u &&
                profile.party_state.Champions[0].DirectionMaximumDamageReceived == 0u;
        }
        CHECK(found_miss, "missed melee attack leaves health and direction unchanged after F0390");
    }

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    /* Keep the verified C04 layout and C38 scheduling, but bind the group to
     * the real red-dragon descriptor.  It always selects RNFireball in
     * CSBWin Monster.cpp and therefore needs no synthetic fallback. */
    raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(25u); /* M003 and F0207 M005 pass after F0228. */

    profile.csbwin_last_monster_attack_time = UINT32_MAX;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 red-dragon attack dispatches at the source timeline boundary");
    CHECK(profile.csbwin_last_monster_attack_time == profile.game_time - 1u,
          "F0207 records the attack attempt at the source tick");
    CHECK(profile.projectiles.count == 1,
          "C38 red dragon admits one real C14 projectile");
    CHECK(profile.projectiles.entries[0].projectileCategory ==
              PROJECTILE_CATEGORY_MAGICAL &&
              profile.projectiles.entries[0].projectileSubtype ==
                  PROJECTILE_SUBTYPE_FIREBALL,
          "C38 red dragon preserves CSB RNFireball subtype and magical class");
    CHECK(profile.projectiles.entries[0].ownerKind == PROJECTILE_OWNER_CREATURE &&
              profile.projectiles.entries[0].ownerIndex == (4 << 12) &&
              profile.projectiles.entries[0].mapX == 1 &&
              profile.projectiles.entries[0].mapY == 1 &&
              profile.projectiles.entries[0].direction == 2,
          "C38 C14 retains source group/creature ownership and geometry");
    CHECK(profile.projectiles.entries[0].cell == 2 ||
              profile.projectiles.entries[0].cell == 3,
          "F0207 passes the centered creature target cell to F0212");
    CHECK(profile.projectiles.entries[0].stepEnergy == 8 &&
              profile.projectiles.entries[0].firstMoveGraceFlag == 1 &&
              profile.projectiles.entries[0].attack > 0,
          "C38 C14 uses CSB monster missile cadence and source attack");
    CHECK(profile.projectiles.entries[0].attack ==
              CREATURE_GetProfile_Compat(CSB_CREATURE_TYPE_RED_DRAGON)->dexterity &&
              profile.projectiles.entries[0].attack !=
                  CREATURE_GetProfile_Compat(CSB_CREATURE_TYPE_RED_DRAGON)->baseAttack,
          "C38 C14 stores source creature Dexterity as F0212 projectile Attack");
    CHECK(count_queued_event_type(
              &profile, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) == 1 &&
              count_queued_event_type(&profile,
                  DM1_EVENT_UPDATE_ASPECT_CREATURE_0) == 1,
          "C38 projectile queues owned C48 movement and C33/C38 source cadence");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500,
          "ranged C38 does not substitute an immediate melee hit");
    {
        struct DM1_EventQueue_V1 projectile_only_queue;
        struct DM1_Event_V1 first_move;
        const int move_index = find_queued_event_type(
            &profile, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS);
        const uint32_t seed_before_impact = profile.csbwin_random_seed;
        uint32_t sound_requests_before_impact = 0u;
        int saw_c48 = 0;
        int reached_party_square = 0;
        int saw_c49 = 0;
        int tick;
        int64_t health_after_c14_hit = -1;

        CHECK(move_index >= 0,
              "natural C04 C14 exposes its scheduled C48 source event");
        if (move_index >= 0) {
            first_move = profile.timeline_queue.events[move_index];
            /* Keep the champion outside the two southbound arrival
             * cells, then move them into the projectile before C49. */
            profile.party_state.Champions[0].Cell = 3;
            CHECK(dm1v1_event_queue_init(
                      &projectile_only_queue, profile.game_time) == 1 &&
                      dm1v1_event_add(&projectile_only_queue, &first_move) == 0,
                  "isolated integration queue retains the natural C48 event as source index zero");
            profile.timeline_queue = projectile_only_queue;
            for (tick = 0; tick < 12 && !saw_c48; ++tick) {
                int dispatch_index;
                if (csb_v1_runtime_tick_v1(&profile) != 1) break;
                for (dispatch_index = 0;
                     dispatch_index < profile.last_timeline_dispatch.count;
                     ++dispatch_index) {
                    if (profile.last_timeline_dispatch
                            .records[dispatch_index].eventType ==
                            DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) {
                        saw_c48 = 1;
                        break;
                    }
                }
            }
            CHECK(saw_c48,
                  "natural C04 fireball dispatches its C48 event through the runtime timeline");
            for (tick = 0; tick < 4 &&
                 profile.projectiles.entries[0].mapY != 2; ++tick) {
                if (csb_v1_runtime_tick_v1(&profile) != 1) break;
                if (profile.last_timeline_dispatch.count > 0 &&
                    profile.last_timeline_dispatch.records[0].eventType ==
                        DM1_EVENT_MOVE_PROJECTILE) {
                    saw_c49 = 1;
                }
            }
            reached_party_square = profile.projectiles.entries[0].mapY == 2;
            CHECK(reached_party_square &&
                      (saw_c49 || find_queued_event_type(
                          &profile, DM1_EVENT_MOVE_PROJECTILE) >= 0) &&
                      profile.csbwin_random_seed == seed_before_impact,
                  "C48 enters the party square without impact or F0216 draws");
            sound_requests_before_impact = profile.audio_runtime.totalRequests;
            profile.party_state.Champions[0].Cell =
                (uint8_t)profile.projectiles.entries[0].cell;
            saw_c49 = 0;
            for (tick = 0; tick < 4 && !saw_c49; ++tick) {
                const int expected_slot =
                    profile.projectiles.entries[0].slotIndex;
                const int expected_map =
                    profile.projectiles.entries[0].mapIndex;
                const int expected_x = profile.projectiles.entries[0].mapX;
                const int expected_y = profile.projectiles.entries[0].mapY;
                const int expected_cell = profile.projectiles.entries[0].cell;
                int dispatch_index;
                if (csb_v1_runtime_tick_v1(&profile) != 1) break;
                for (dispatch_index = 0;
                     dispatch_index < profile.last_timeline_dispatch.count;
                     ++dispatch_index) {
                    const struct DM1_DispatchRecord_V1 *record =
                        &profile.last_timeline_dispatch.records[dispatch_index];
                    if (profile.last_timeline_dispatch
                            .records[dispatch_index].eventType ==
                            DM1_EVENT_MOVE_PROJECTILE &&
                        record->aux0 == expected_slot &&
                        record->mapIndex == expected_map &&
                        record->mapX == expected_x &&
                        record->mapY == expected_y &&
                        record->cell == expected_cell) {
                        saw_c49 = 1;
                        break;
                    }
                }
            }
            CHECK(saw_c49,
                  "natural C04 C14 requeues and dispatches its C49 event");
            CHECK(saw_c49 && profile.party_state.Champions[0].CurrentHealth < 500 &&
                      profile.csbwin_random_seed != seed_before_impact,
                  "C49 current-square hit applies F0216 damage and advances persistent G0349");
            health_after_c14_hit = profile.party_state.Champions[0].CurrentHealth;
            if (saw_c49 && profile.explosions.count > 0) {
                const uint32_t seed_after_f0213 = profile.csbwin_random_seed;
                const uint32_t sound_requests_after_f0213 =
                    profile.audio_runtime.totalRequests;
                const int expected_sound =
                    profile.explosions.entries[0].attack > 80
                        ? CSB_V1_SOUND_STRONG_EXPLOSION
                        : CSB_V1_ATARI_ST_SOUND_WEAK_EXPLOSION;
                CHECK(health_after_c14_hit < 500 &&
                          profile.explosions.entries[0].sourceC25Priority ==
                              EXPLOSION_CSB_INITIAL_BURST_APPLIED_PC34,
                      "F0213 applies the C15 fireball burst at creation and records its C25 receipt");
                CHECK(sound_requests_after_f0213 ==
                          sound_requests_before_impact + 1u &&
                          profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
                          profile.audio_runtime.lastPlayedSoundIndex == expected_sound,
                      "F0213 requests the correct Atari ST explosion sound exactly once at C15 creation");
                CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
                      "C25 fireball runs on the tick following its F0213 creation");
                CHECK(profile.party_state.Champions[0].CurrentHealth ==
                          health_after_c14_hit,
                      "C25 preserves F0213 damage without applying a duplicate party hit");
                CHECK(profile.csbwin_random_seed != seed_after_f0213,
                      "C25 advances G0349 for its independent door/AoE draw");
                CHECK(profile.audio_runtime.totalRequests ==
                          sound_requests_after_f0213,
                      "C25 does not replay the F0213 creation sound");
            } else {
                CHECK(0, "F0213 creates and marks the C15 fireball burst");
                CHECK(0, "F0213 requests one source explosion sound");
                CHECK(0, "C25 executes once after F0213 creation");
                CHECK(0, "C25 does not duplicate the F0213 party hit");
                CHECK(0, "C25 consumes its independent G0349 draw");
                CHECK(0, "C25 does not replay the F0213 creation sound");
            }
        }
    }
}

static void test_csb_potion_shield_native_event(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    size_t i;
    for (i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        uint8_t raw[160];
        uint16_t thing = (uint16_t)(THING_TYPE_POTION << 10);
        int tick, found = 0;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
        dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
        test_put_le16(raw, 82, THING_ENDOFLIST);
        test_put_le16(raw, 84, (12u << 8) | 80u);
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.variant_id = variants[i];
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderHandThing = thing;
        profile.leader_index = 0;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].Load = 100;
        CHECK(csb_v1_runtime_consume_potion_from_leader_hand_pc34(&profile, 0),
              "F0349 consumes the native shield potion");
        for (tick = 0; tick < profile.timeline_queue.maxEvents; ++tick) {
            const struct DM1_Event_V1 *event = &profile.timeline_queue.events[tick];
            if (event->type != DM1_EVENT_CHAMPION_SHIELD) continue;
            found = 1;
            CHECK(event->b_mapX == (i == 2 ? 16 : 0) &&
                  event->b_mapY == (i == 2 ? 0 : 16),
                  "C72 stores defense in the platform's native byte order");
        }
        CHECK(found && profile.party_state.Champions[0].ShieldStrength == 16,
              "F0349 installs a 16-point shield and schedules its expiry");
        for (tick = 0; tick <= 256; ++tick) csb_v1_runtime_tick_v1(&profile);
        CHECK(profile.party_state.Champions[0].ShieldStrength == 0,
              "C72 removes exactly the potion's shield defense");
    }
}

static void test_csb_f0349_vi_potion_without_random(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[160];
    CSB_V1_Champion *champion;
    uint16_t thing = (uint16_t)(THING_TYPE_POTION << 10);
    int accepted;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    test_put_le16(raw, 84, (14u << 8) | 80u);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderHandThing = thing;
    profile.leader_index = 0;
    profile.csbwin_random_seed_valid = 0;
    champion = &profile.party_state.Champions[0];
    champion->CurrentHealth = 50;
    champion->MaximumHealth = 100;
    champion->Load = 100;
    champion->Wounds = 1;
    accepted = csb_v1_runtime_consume_potion_from_leader_hand_pc34(&profile, 0);
    CHECK(!accepted && champion->CurrentHealth == 50 && champion->Wounds == 1 &&
              champion->Load == 100 && (raw[85] & 0x7f) == 14,
          "F0349 wounded Vi requires a source random draw before mutation");
    champion->Wounds = 0;
    accepted = csb_v1_runtime_consume_potion_from_leader_hand_pc34(&profile, 0);
    CHECK(accepted && champion->CurrentHealth > 50 && champion->Wounds == 0 &&
              (raw[85] & 0x7f) == 20 && !profile.csbwin_random_seed_valid,
          "F0349 unwounded Vi heals and returns an empty flask without a random draw");
}

static void test_csb_f0349_candidate_hand_guard(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[160];
    int family;

    for (family = 0; family < 4; ++family) {
        CSB_V1_Champion *champion;
        uint16_t thing;
        uint16_t word;
        int rejected, accepted;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        if (family < 2) {
            dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
            dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
            thing = THING_TYPE_POTION << 10;
            word = (uint16_t)(((family == 0 ? 15u : 6u) << 8) | 80u);
        } else {
            dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
            dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
            thing = THING_TYPE_JUNK << 10;
            word = (uint16_t)(family == 2 ? (1u | (1u << 14)) : 29u);
        }
        test_put_le16(raw, 82, THING_ENDOFLIST);
        test_put_le16(raw, 84, word);
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.variant_id = CSB_V1_VARIANT_ST_F20E;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderHandThing = thing;
        profile.leader_index = 0;
        champion = &profile.party_state.Champions[0];
        champion->CurrentHealth = champion->MaximumHealth = 100;
        champion->Load = 100;
        champion->Water = champion->Food = 0;
        profile.candidate_champion_ordinal = 1;
        if (family == 0)
            rejected = csb_v1_runtime_consume_water_potion_from_leader_hand_pc34(&profile, 0);
        else if (family == 1)
            rejected = csb_v1_runtime_consume_potion_from_leader_hand_pc34(&profile, 0);
        else if (family == 2)
            rejected = csb_v1_runtime_drink_waterskin_from_leader_hand_pc34(&profile, 0);
        else
            rejected = csb_v1_runtime_consume_food_from_leader_hand_pc34(&profile, 0);
        CHECK(!rejected && profile.party_state.LeaderHandThing == thing &&
                  champion->Load == 100 && champion->Water == 0 && champion->Food == 0 &&
                  (uint16_t)(raw[84] | ((uint16_t)raw[85] << 8)) == word,
              "F0349 candidate refuses held consumables without mutation");

        profile.candidate_champion_ordinal = 0;
        /* PANEL.C F0349 clamps both vitals after every consumed object,
         * including water, waterskins and food, not only other potions. */
        champion->CurrentHealth = 101;
        champion->MaximumHealth = 100;
        champion->CurrentStamina = 51;
        champion->MaximumStamina = 50;
        if (family == 0)
            accepted = csb_v1_runtime_consume_water_potion_from_leader_hand_pc34(&profile, 0);
        else if (family == 1)
            accepted = csb_v1_runtime_consume_potion_from_leader_hand_pc34(&profile, 0);
        else if (family == 2)
            accepted = csb_v1_runtime_drink_waterskin_from_leader_hand_pc34(&profile, 0);
        else
            accepted = csb_v1_runtime_consume_food_from_leader_hand_pc34(&profile, 0);
        CHECK(accepted, "F0349 permits the same held consumable after leaving the mirror");
        CHECK(profile.audio_runtime.totalRequests == (family == 3 ? 0u : 1u),
              "F0349 retained drinks swallow immediately while food defers C08 to presentation");
        CHECK(champion->CurrentHealth == 100 && champion->CurrentStamina == 50,
              "F0349 clamps both vitals after every held consumable");
    }
}

static void test_csb_f0297_f0298_floor_hand_load(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[160];
    uint16_t thing = (uint16_t)(THING_TYPE_JUNK << 10);
    uint16_t grabbed = THING_NONE;
    CSB_V1_Champion *leader;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 62, 0);
    test_put_le16(raw, 66, thing);
    test_put_le16(raw, 82, THING_ENDOFLIST);
    test_put_le16(raw, 84, 29u); /* C09 apple, F0140 weight 4. */
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 1;
    profile.party_dir = 0;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderHandThing = THING_NONE;
    profile.leader_index = 0;
    leader = &profile.party_state.Champions[0];
    leader->Load = 100;
    leader->Attributes = 0;
    CHECK(csb_v1_runtime_grab_floor_object_for_view_cell_pc34(
              &profile, 0, &grabbed) && grabbed == thing &&
              leader->Load == 104 &&
              (leader->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_LOAD),
          "F0373/F0297 adds the exact held C09 weight to the leader");
    leader->Attributes = 0;
    CHECK(csb_v1_runtime_drop_leader_hand_for_view_cell_pc34(&profile, 0) &&
              profile.party_state.LeaderHandThing == THING_NONE &&
              leader->Load == 100 &&
              (leader->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_LOAD),
          "F0374/F0298 removes the held C09 weight from the leader");
}

static void test_csb_f0165_zokathra_reclaims_junk(void)
{
    CSB_V1_DungeonData d;
    CSB_V1_RuntimeProfile p, before;
    CSB_V1_Champion *c;
    CSB_V1_TorchCastReceiptPc34 receipt;
    uint8_t raw[600], saved[600];
    uint16_t junk = (uint16_t)(THING_TYPE_JUNK << 10);
    uint16_t sensor = (uint16_t)(3 << 10);
    int mode;
    for (mode = 0; mode < 6; ++mode) {
        memset(&d, 0, sizeof(d));
        memset(raw, 0, sizeof(raw));
        d.level_count = 1;
        d.level_widths[0] = d.level_heights[0] = 8;
        d.level_offsets[0] = 100;
        d.square_bytes = 1;
        d.raw_data = raw;
        d.raw_size = sizeof(raw);
        d.square_first_thing_base = 300;
        d.square_first_thing_count = 1;
        d.thing_data_bases[THING_TYPE_JUNK] = 400;
        d.thing_type_counts[THING_TYPE_JUNK] = 4;
        d.thing_data_bases[3] = 440;
        d.thing_type_counts[3] = 1;
        for (int i = 0; i < 64; ++i) raw[100 + i] = 1u << 5;
        for (int i = 0; i < 4; ++i) test_put_le16(raw, 400 + i * 4,
            i ? THING_NONE : THING_ENDOFLIST);
        test_put_le16(raw, 402, mode == 2 ? 0x80u | 29u : 29u);
        if (mode == 1) {
            raw[100 + 1 * 8 + 1] |= 0x10u;
            for (int x = 2; x < 8; ++x) test_put_le16(raw, 60 + x * 2, 1);
        } else raw[100 + 7 * 8 + 7] |= 0x10u;
        test_put_le16(raw, 300, (mode == 3 || mode == 5) ? sensor : junk);
        if (mode == 3 || mode == 5) {
            test_put_le16(raw, 440, junk);
            test_put_le16(raw, 442, mode == 3 ? 1u : 0u);
        }
        csb_v1_runtime_init(&p, NULL);
        p.dungeon_handle = &d;
        p.variant_id = CSB_V1_VARIANT_ST_F20E;
        p.current_level = 0;
        p.party_x = p.party_y = 1;
        p.party_state_valid = 1;
        p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 3;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1;
        c->SkillExperience[3] = 100000;
        c->EnableActionEventIndex = -1;
        c->ActionIndex = CSB_V1_ACTION_NONE;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6b;
        c->Incantation[2] = 0x6e; c->Incantation[3] = 0x76;
        if (mode == 4) p.game_time = 0xffffffu;
        before = p;
        memcpy(saved, raw, sizeof(raw));
        if (mode == 4) {
            CHECK(!csb_v1_runtime_cast_zokathra_pc34(
                      &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) &&
                      !memcmp(&p, &before, sizeof(p)) && !memcmp(raw, saved, sizeof(raw)),
                  "F0165 reclamation rolls back with failed Zokathra C11");
            continue;
        }
        CHECK(csb_v1_runtime_cast_zokathra_pc34(
                  &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) && receipt.result == 1,
              "F0165 Zokathra cast completes");
        if (mode == 0)
            CHECK(c->Slots[CSB_V1_SLOT_READY_HAND] == junk &&
                      !(raw[100 + 7 * 8 + 7] & 0x10u) &&
                      test_get_le16(raw, 300) == THING_NONE &&
                      test_get_le16(raw, 402) == 51,
                  "F0165 reclaims remote JUNK and removes its last square entry");
        if (mode == 1 || mode == 2 || mode == 3)
            CHECK(c->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE &&
                      !memcmp(raw, saved, sizeof(raw)),
                  "F0165 preserves party proximity, protected JUNK and active sensors");
        if (mode == 5)
            CHECK(c->Slots[CSB_V1_SLOT_READY_HAND] == junk &&
                      test_get_le16(raw, 300) == sensor &&
                      test_get_le16(raw, 440) == THING_ENDOFLIST &&
                      (raw[100 + 7 * 8 + 7] & 0x10u),
                  "F0165 unlinks JUNK after a disabled sensor without removing the square");
    }
}

static void test_csb_f0412_zokathra(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile p, before;
    CSB_V1_Champion *c;
    CSB_V1_TorchCastReceiptPc34 receipt;
    uint8_t raw[160], saved[160];
    const uint16_t junk = (uint16_t)(THING_TYPE_JUNK << 10);
    int case_index;
    for (case_index = 0; case_index < 6; ++case_index) {
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
        dungeon.thing_type_counts[THING_TYPE_JUNK] = 6;
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        raw[real_format_square_offset(1, 1)] |= 0x10u;
        test_put_le16(raw, 62, 0);
        test_put_le16(raw, 66, THING_ENDOFLIST);
        for (int i = 0; i < 6; ++i) {
            test_put_le16(raw, 82 + 4*i, i < 2 ? THING_ENDOFLIST : THING_NONE);
            test_put_le16(raw, 84 + 4*i, i < 2 ? 29 : 0);
        }
        csb_v1_runtime_init(&p, NULL);
        p.dungeon_handle = &dungeon;
        p.variant_id = CSB_V1_VARIANT_ST_F20E;
        p.current_level = 0;
        p.party_x = p.party_y = 1;
        p.party_state_valid = 1;
        p.party_state.ChampionCount = 1;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = 3;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = c->MaximumHealth = 100;
        c->SkillExperienceValid = 1;
        c->SkillExperience[3] = 100000;
        c->EnableActionEventIndex = -1;
        c->ActionIndex = CSB_V1_ACTION_NONE;
        for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
        c->Incantation[0] = 0x60; c->Incantation[1] = 0x6b;
        c->Incantation[2] = 0x6e; c->Incantation[3] = 0x76;
        if (case_index == 1 || case_index == 2 || case_index == 3) c->Slots[CSB_V1_SLOT_READY_HAND] = junk;
        if (case_index == 2 || case_index == 3) c->Slots[CSB_V1_SLOT_ACTION_HAND] = junk | 1;
        if (case_index == 3) p.game_time = 0xffffffu;
        if (case_index == 4) dungeon.thing_type_counts[THING_TYPE_JUNK] = 3;
        if (case_index == 5) {
            c->Incantation[0] = 0x65;
            c->SkillExperience[3] = 0;
            c->Statistics[CSB_V1_STAT_WIS][CSB_V1_STAT_CUR] = 0;
            p.csbwin_random_seed = 0;
        }
        before = p;
        memcpy(saved, raw, sizeof(raw));
        if (case_index == 3) {
            CHECK(!csb_v1_runtime_cast_zokathra_pc34(
                      &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) &&
                      !memcmp(&p, &before, sizeof(p)) &&
                      !memcmp(raw, saved, sizeof(raw)),
                  "F0412 Zokathra rolls back raw allocation and state on C11 failure");
            continue;
        }
        if (case_index == 4) {
            CHECK(csb_v1_runtime_cast_zokathra_pc34(
                      &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) &&
                      receipt.result == 1 && c->Incantation[0] == 0 &&
                      c->EnableActionEventIndex >= 0 &&
                      !memcmp(raw, saved, sizeof(raw)) &&
                      c->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE,
                  "F0412 Zokathra exhausted pool preserves reserved bones and awards cast");
            continue;
        }
        if (case_index == 5) {
            CHECK(csb_v1_runtime_cast_zokathra_pc34(
                      &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) &&
                      receipt.result == 2 && receipt.experience > 0 &&
                      c->Incantation[0] == 0 && c->EnableActionEventIndex == -1 &&
                      !memcmp(raw, saved, sizeof(raw)),
                  "F0412 Zokathra practice failure awards XP without allocating");
            continue;
        }
        CHECK(csb_v1_runtime_cast_zokathra_pc34(
                  &p, 0, 0x006b6e76u, 0, 3, 0x3c73u, &receipt) &&
                  receipt.result == 1 && receipt.disabled_ticks == 15 &&
                  c->Incantation[0] == 0 && c->SymbolStep == 0 &&
                  c->EnableActionEventIndex >= 0 &&
                  test_get_le16(raw, 90) == THING_ENDOFLIST &&
                  test_get_le16(raw, 92) == 51,
              "F0412 Zokathra allocates native ordinary JUNK and schedules C11");
        if (case_index == 0)
            CHECK(c->Slots[CSB_V1_SLOT_READY_HAND] == (junk | 2),
                  "F0412 Zokathra prefers ready hand");
        if (case_index == 1)
            CHECK(c->Slots[CSB_V1_SLOT_ACTION_HAND] == (junk | 2),
                  "F0412 Zokathra uses action hand when ready is occupied");
        if (case_index == 2)
            CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1) == (junk | 2) &&
                      c->Slots[CSB_V1_SLOT_READY_HAND] == junk &&
                      c->Slots[CSB_V1_SLOT_ACTION_HAND] == (junk | 1),
                  "F0412 Zokathra moves to party square with both hands occupied");
    }
}
static void test_csb_f0403_native_charge_status(void)
{
    CSB_V1_DungeonData d;
    CSB_V1_RuntimeProfile p;
    uint8_t raw[160];
    CSB_V1_Champion *c;
    int success;
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.thing_data_bases[THING_TYPE_JUNK] = 82;
    d.thing_type_counts[THING_TYPE_JUNK] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    test_put_le16(raw, 84, (2u << 14) | 29u);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &d;
    p.variant_id = CSB_V1_VARIANT_ST20_EN;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 2;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = 100;
    c->CurrentMana = 3;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_JUNK << 10;
    c->Attributes = p.party_state.Champions[1].Attributes = 0;
    CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 1, &success) &&
              !success && test_get_le16(raw, 84) == ((2u << 14) | 29u) &&
              (c->Attributes & 0x1000u) &&
              (p.party_state.Champions[1].Attributes & 0x1000u),
          "F0403 partial shield refreshes party status without spending a charge");
    c->CurrentMana = 4;
    CHECK(csb_v1_runtime_action_shield_f0403_pc34(&p, 0, 0, &success) &&
              success && test_get_le16(raw, 84) == ((1u << 14) | 29u),
          "F0405 full shield spends the native action-hand charge once");
    c->Attributes = p.party_state.Champions[1].Attributes = 0;
    p.game_time = 140;
    CHECK(csb_v1_runtime_tick_v1(&p) &&
              (c->Attributes & 0x1000u) &&
              (p.party_state.Champions[1].Attributes & 0x1000u),
          "C77 expiry refreshes all champion status boxes");
}


static void test_csb_f0412_ku_potion(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *champion;
    CSB_V1_TorchCastReceiptPc34 receipt;
    uint8_t raw[160];
    uint16_t flask = (uint16_t)(THING_TYPE_POTION << 10);
    uint32_t seed;
    int power;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    test_put_le16(raw, 84, (20u << 8) | 77u);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0;
    champion = &profile.party_state.Champions[0];
    champion->CurrentHealth = champion->MaximumHealth = 100;
    champion->SkillExperienceValid = 1;
    champion->SkillExperience[13] = 100000;
    champion->EnableActionEventIndex = -1;
    champion->ActionIndex = CSB_V1_ACTION_NONE;
    champion->Load = 100;
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) champion->Slots[i] = THING_NONE;
    champion->Slots[CSB_V1_SLOT_HEAD] = flask;
    champion->Incantation[0] = 0x60;
    champion->Incantation[1] = 0x69;
    champion->Incantation[2] = 0x70;
    champion->Incantation[3] = 0x72;
    champion->SymbolStep = 0;
    CHECK(csb_v1_runtime_cast_potion_pc34(&profile, 0, 0, 0x00697072u,
              4, 13, 0x3c71u, &receipt) && receipt.result == 3 &&
              champion->Incantation[0] == 0x60 && champion->Incantation[3] == 0x72 &&
              champion->SkillExperience[13] == 100000 && champion->Load == 100 &&
              profile.csbwin_random_seed != 0 && profile.timeline_queue.eventCount == 0 &&
              test_get_le16(raw, 84) == ((20u << 8) | 77u),
          "F0412 missing hand flask retains runes and awards no XP after skill rolls");
    champion->Slots[CSB_V1_SLOT_HEAD] = THING_NONE;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = flask;
    profile.csbwin_random_seed = 0;
    seed = 0;
    seed = seed * UINT32_C(0xbb40e62d) + 11u; /* experience */
    seed = seed * UINT32_C(0xbb40e62d) + 11u; /* potion power */
    power = (int)((seed >> 8) & 15u) + 40;
    CHECK(csb_v1_runtime_cast_potion_pc34(&profile, 0, 0, 0x00697072u,
              4, 13, 0x3c71u, &receipt) && receipt.result == 1 &&
              test_get_le16(raw, 84) == ((7u << 8) | (unsigned)power) &&
              champion->Load == 102 && champion->Incantation[0] == 0 &&
              champion->SymbolStep == 0 && champion->EnableActionEventIndex >= 0 &&
              profile.csbwin_random_seed == seed,
          "F0412 Ku potion fills the action flask, awards XP and schedules C11");
}

static void test_csb_f0411_f0412_flask(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *champion;
    uint8_t raw[160];
    uint16_t ready = (uint16_t)(THING_TYPE_POTION << 10);
    uint16_t action = (uint16_t)(ready | 1u);
    uint16_t pack = (uint16_t)(ready | 2u);
    uint16_t found = THING_NONE;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
    dungeon.thing_type_counts[THING_TYPE_POTION] = 3;
    for (int i = 0; i < 3; ++i) {
        test_put_le16(raw, 82 + 4*i, THING_ENDOFLIST);
        test_put_le16(raw, 84 + 4*i, (20u << 8) | 77u);
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0;
    champion = &profile.party_state.Champions[0];
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) champion->Slots[i] = THING_NONE;
    champion->Slots[CSB_V1_SLOT_READY_HAND] = ready;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = action;
    champion->Slots[CSB_V1_SLOT_HEAD] = pack;
    champion->Load = 100;
    champion->Attributes = 0;
    CHECK(csb_v1_runtime_find_empty_flask_f0411_pc34(&profile, 0, &found) &&
              found == action && profile.csbwin_random_seed == 0,
          "F0411 selects action before ready hand without drawing RNG");
    CHECK(csb_v1_runtime_fill_flask_f0412_pc34(&profile, 0, 0, 6, 1, &found) &&
              found == action && test_get_le16(raw, 88) == ((6u << 8) | 40u) &&
              test_get_le16(raw, 84) == ((20u << 8) | 77u) &&
              champion->Load == 102 &&
              (champion->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_LOAD) &&
              profile.csbwin_random_seed == 11u,
          "F0412 fills the same action-hand C08, charges weight and draws power");
    CHECK(csb_v1_runtime_find_empty_flask_f0411_pc34(&profile, 0, &found) &&
              found == ready,
          "F0411 falls back to ready hand after action flask is filled");
    CHECK(csb_v1_runtime_fill_flask_f0412_pc34(&profile, 0, -1, 15, 6, &found) &&
              found == ready && champion->Load == 104 &&
              ((test_get_le16(raw, 84) >> 8) & 127u) == 15u,
          "F0412 fills ready hand with source potion type and weight");
    {
        uint32_t seed = profile.csbwin_random_seed;
        CHECK(!csb_v1_runtime_find_empty_flask_f0411_pc34(&profile, 0, &found) &&
                  found == THING_NONE &&
                  !csb_v1_runtime_fill_flask_f0412_pc34(&profile, 0, 0, 6, 1, &found) &&
                  profile.csbwin_random_seed == seed && champion->Load == 104 &&
                  test_get_le16(raw, 92) == ((20u << 8) | 77u),
              "F0411 never searches backpack and missing flask leaves RNG and records unchanged");
    }
}

static void test_csb_f0216_champion_junk(void)
{
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    struct ProjectileInstance_Compat projectile;
    struct RngState_Compat rng;
    DM1ProjectileImpactReceipt_Compat receipt;
    const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_AMIGA35_EN
    };
    int i;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    raw[84] = 0; /* C10 subtype 0, F0140 weight 1. */
    memset(&projectile, 0, sizeof(projectile));
    projectile.ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile.projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile.projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile.reserved1 = THING_TYPE_JUNK << 10;
    projectile.kineticEnergy = 73;
    projectile.attack = 200;
    for (i = 0; i < 2; ++i) {
        uint32_t expected_seed = 0x216u;
        int attack = test_source_random(&expected_seed, 4);
        attack += i ? 1 : 0; /* MEDIA722 full F0140 vs MEDIA029 half. */
        attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
        attack += test_source_random(&expected_seed, (attack >> 1) + 1);
        attack += test_source_random(&expected_seed, 4);
        {
            int reduced = attack - (32 - (projectile.attack >> 3));
            if ((attack >> 1) > reduced) reduced = attack >> 1;
            rng.seed = 0x216u;
            CHECK(csb_v1_runtime_projectile_impact_f0216_for_source_in_dungeon(
                      &projectile, &dungeon, variants[i], 19,
                      PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
                      receipt.impactAttack == reduced &&
                      receipt.attackTypeCode == COMBAT_ATTACK_BLUNT &&
                      rng.seed == expected_seed,
                  "Champion C10 F0216 uses source weight and shared RNG");
        }
    }
    raw[84] = 127; /* Unsupported junk subtype must not consume RNG. */
    rng.seed = 0x216u;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source_in_dungeon(
              &projectile, &dungeon, variants[0], 19,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
              rng.seed == 0x216u,
          "Invalid champion C10 source is rejected without RNG");
}

static void test_csb_f0328_projectile_overflow_drops_object(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    CSB_V1_Champion *c;
    uint8_t raw[160];
    int slot = -1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    /* Preallocate the square's first-thing entry, initially empty. */
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    raw[real_format_square_offset(1, 1)] |= 0x10u;
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, THING_ENDOFLIST);
    test_put_le16(raw, 82, THING_ENDOFLIST);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 1;
    p.party_dir = 1;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = 123;
    c = &p.party_state.Champions[0];
    c->CurrentHealth = c->MaximumHealth = 100;
    c->CurrentStamina = c->MaximumStamina = 100;
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_JUNK << 10;
    p.projectiles.count = PROJECTILE_LIST_CAPACITY;
    CHECK(csb_v1_runtime_throw_action_hand_from_side_pc34(&p, 0, 1, &slot) &&
              slot == -1 && p.projectiles.count == PROJECTILE_LIST_CAPACITY &&
              c->Slots[CSB_V1_SLOT_ACTION_HAND] == THING_NONE &&
              c->CurrentStamina < 100 &&
              csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1) ==
                  ((THING_TYPE_JUNK << 10) | (2 << 14)),
          "CSB F0212 full pool drops F0328 object on launch square");
}

static void test_csb_f0297_f0298_cursor_load_transfer(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    const uint16_t a = THING_TYPE_JUNK << 10;
    const uint16_t b = (THING_TYPE_JUNK << 10) | 1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 2;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    test_put_le16(raw, 84, 0); /* C09 subtype 0 weighs 1 */
    test_put_le16(raw, 86, THING_ENDOFLIST);
    test_put_le16(raw, 88, 1); /* C09 subtype 1 weighs 3 */
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.party_state_valid = 1;
    p.party_state.ChampionCount = p.champion_count = 2;
    p.leader_index = p.party_state.LeaderIndex = 0;
    p.party_state.LeaderHandThing = THING_NONE;
    for (int i = 0; i < 2; ++i) {
        CSB_V1_Champion *c = &p.party_state.Champions[i];
        c->CurrentHealth = c->MaximumHealth = 100;
        for (int j = 0; j < CSB_V1_SLOT_COUNT; ++j) c->Slots[j] = THING_NONE;
    }
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(&p, 0, 0, a) &&
          csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(&p, b) &&
          p.party_state.Champions[0].Load == 4,
          "F0297 includes cursor weight alongside leader possessions");
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(&p, 0, 0, b) &&
          csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(&p, THING_NONE) &&
          csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(&p, a) &&
          p.party_state.Champions[0].Load == 4 &&
          p.party_state.Champions[0].Slots[0] == b &&
          p.party_state.LeaderHandThing == a,
          "F0302 swap preserves cursor and possession loads");
    CHECK(csb_v1_runtime_set_leader(&p, 1) == 0 &&
          p.party_state.Champions[0].Load == 3 &&
          p.party_state.Champions[1].Load == 1 &&
          csb_v1_runtime_recompute_champion_load_pc34_compat(&p, 0) == 3 &&
          csb_v1_runtime_recompute_champion_load_pc34_compat(&p, 1) == 1,
          "F0368 transfers cursor weight to the new leader and import rebuild agrees");
    CHECK(csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(&p, THING_NONE) &&
          p.party_state.Champions[1].Load == 0 &&
          csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(&p, THING_NONE) &&
          p.party_state.Champions[1].Load == 0,
          "F0298 removes cursor weight once");
}

static void test_csb_f0328_c10_party_impact(void)
{
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *champion;
    uint32_t launch_seed;
    int slot = -1;
    int tick;
    int arrived = 0;
    int hit = 0;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 82;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    raw[84] = 0; /* Authentic C10 subtype 0. */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_dir = 3;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    champion = &profile.party_state.Champions[0];
    champion->CurrentHealth = champion->MaximumHealth = 100;
    champion->CurrentStamina = champion->MaximumStamina = 100;
    champion->Attributes = 0;
    champion->Cell = 1;
    champion->Direction = 3;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_JUNK << 10;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0xC050u;

    CHECK(csb_v1_runtime_throw_action_hand_from_side_pc34(
              &profile, 0, 1, &slot) && slot == 0 &&
              champion->Slots[CSB_V1_SLOT_ACTION_HAND] == THING_NONE &&
              profile.projectiles.count == 1 &&
              profile.projectiles.entries[slot].reserved1 == (THING_TYPE_JUNK << 10) &&
              profile.projectiles.entries[slot].ownerKind == PROJECTILE_OWNER_CHAMPION,
          "F0328 removes the C10 from the hand and launches its exact identity");
    launch_seed = profile.csbwin_random_seed;
    /* Move the party into the destination square after the native throw. */
    profile.party_x = 0;
    for (tick = 0; tick < 32 && profile.projectiles.count; ++tick) {
        (void)csb_v1_runtime_tick_v1(&profile);
        if (profile.projectiles.count &&
            profile.projectiles.entries[slot].mapX == 0 &&
            profile.projectiles.entries[slot].mapY == 1) {
            arrived = 1;
            CHECK(champion->CurrentHealth == 100 &&
                      profile.csbwin_random_seed == launch_seed,
                  "F0328 C10 enters party square before C49 resolves impact");
        }
        if (!profile.projectiles.count && champion->CurrentHealth < 100)
            hit = 1;
    }
    CHECK(arrived && hit && profile.projectiles.count == 0 &&
              profile.csbwin_random_seed != launch_seed,
          "F0328 C10 reaches C49, damages the champion and consumes shared RNG");
}

/* MENU.C F0407 removes C00, then F0326 creates C48, and only the
 * common F0407 tail creates C11. F0212 drops the Thing when F0165 cannot
 * discard any protected nearby projectile. */
static void test_csb_f0326_shoot_pool_and_order(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    CSB_V1_Champion *c;
    uint8_t raw[160];
    int slot, c48, i;
    for (int full = 0; full <= 1; ++full) {
        make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
        d.thing_data_bases[THING_TYPE_WEAPON] = 100;
        d.thing_type_counts[THING_TYPE_WEAPON] = 2;
        d.square_first_thing_base = 80;
        d.square_first_thing_count = 1;
        memset(raw + 60, 0, 6); /* column cumulative Thing counts */
        raw[0] |= 0x10;
        test_put_le16(raw, 80, THING_ENDOFLIST);
        test_put_le16(raw, 100, THING_ENDOFLIST);
        raw[102] = 25; /* bow */
        test_put_le16(raw, 104, THING_ENDOFLIST);
        raw[106] = 27; /* arrow */
        csb_v1_runtime_init(&p, NULL);
        p.dungeon_handle = &d;
        p.party_x = p.party_y = 0;
        p.party_state_valid = 1;
        p.party_state.ChampionCount = 1;
        c = &p.party_state.Champions[0];
        c->CurrentHealth = 100;
        c->Load = 100;
        c->EnableActionEventIndex = -1;
        c->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_WEAPON << 10;
        c->Slots[CSB_V1_SLOT_READY_HAND] = (THING_TYPE_WEAPON << 10) | 1;
        if (full) {
            p.projectiles.count = PROJECTILE_LIST_CAPACITY;
            for (i = 0; i < PROJECTILE_LIST_CAPACITY; ++i) {
                p.projectiles.entries[i].reserved3 = 1;
                p.projectiles.entries[i].mapIndex = 0;
            }
        }
        CHECK(csb_v1_runtime_shoot_ready_hand(&p, 0, &slot) == 1 &&
              c->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE && c->Load < 100,
              "F0407 removes the ready-hand load before F0326 even when C14 is exhausted");
        if (full) {
            CHECK(slot == -1 && p.projectiles.count == PROJECTILE_LIST_CAPACITY &&
                  (test_get_le16(raw, 80) & 0x3fffu) ==
                    ((THING_TYPE_WEAPON << 10) | 1),
                  "F0212 drops ammunition on the party square when all C14s are protected");
        } else {
            c48 = find_queued_event_type(&p, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS);
            CHECK(slot >= 0 && c48 >= 0 && c->EnableActionEventIndex == -1 &&
                  csb_v1_runtime_schedule_enable_action_pc34(&p, 0, 4) &&
                  c->EnableActionEventIndex > c48,
                  "F0326 publishes C48 before the F0407 common-tail C11");
        }
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
}

static void test_csb_f0406_shoot_facing_for_variant(int variant)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_Champion *champion;
    int slot = -1;

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 82;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 2;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    raw[84] = 25; /* C05 bow, class 20 */
    test_put_le16(raw, 86, THING_ENDOFLIST);
    raw[88] = 27; /* C05 arrow, class 10 */
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = variant;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_dir = 2;
    champion = &profile.party_state.Champions[0];
    champion->CurrentHealth = 100;
    champion->Direction = 1;
    champion->Attributes = 0;
    champion->Slots[CSB_V1_SLOT_ACTION_HAND] = THING_TYPE_WEAPON << 10;
    champion->Slots[CSB_V1_SLOT_READY_HAND] = THING_TYPE_WEAPON << 10;
    CHECK(!csb_v1_runtime_shoot_ready_hand(&profile, 0, &slot) &&
              champion->Direction == 1 && champion->Attributes == 0 &&
              profile.projectiles.count == 0 &&
              profile.audio_runtime.totalRequests == 0,
          "F0407 invalid ammunition does not face the champion or request sound");
    champion->Slots[CSB_V1_SLOT_READY_HAND] = (THING_TYPE_WEAPON << 10) | 1;
    int fired = csb_v1_runtime_shoot_ready_hand(&profile, 0, &slot);
    CHECK(fired &&
              slot >= 0 && champion->Direction == 2 &&
              (champion->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) &&
              champion->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE &&
              profile.projectiles.entries[slot].reserved1 ==
                  ((THING_TYPE_WEAPON << 10) | 1),
          "F0407 valid SHOOT faces party before F0326 and preserves the C05");
    CHECK(profile.audio_runtime.totalRequests == 1u &&
              ((variant == CSB_V1_VARIANT_ST21_EN &&
                profile.audio_runtime.pendingSoundIndex == 16) ||
               (variant == CSB_V1_VARIANT_AMIGA31_EN &&
                profile.audio_runtime.amigaPendingSoundIndex[0] == 13) ||
               (variant == CSB_V1_VARIANT_FMTOWNS_EN &&
                profile.audio_runtime.fmtownsPendingVolume[13] > 0)),
          "F0407 SHOOT requests edition-specific M563 once after ammo validation");
}

static void test_csb_f0406_shoot_facing(void)
{
    test_csb_f0406_shoot_facing_for_variant(CSB_V1_VARIANT_ST21_EN);
    test_csb_f0406_shoot_facing_for_variant(CSB_V1_VARIANT_AMIGA31_EN);
    test_csb_f0406_shoot_facing_for_variant(CSB_V1_VARIANT_FMTOWNS_EN);
}

static void test_csb_f0216_natural_projectile_source_adapter(void)
{
    static const CSB_V1_VariantId c05_variants[] = {
        CSB_V1_VARIANT_ST_F20E,
        CSB_V1_VARIANT_AMIGA31_EN,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    static const char *const c05_variant_names[] = {
        "Atari ST MEDIA029",
        "Amiga MEDIA722",
        "FMTowns MEDIA720/029"
    };
    CSB_V1_DungeonData dungeon;
    uint8_t dungeon_raw[128];
    struct ProjectileInstance_Compat projectile;
    struct RngState_Compat rng;
    DM1ProjectileImpactReceipt_Compat receipt;
    uint32_t expected_seed;
    char c05_message[96];
    int attack;
    int expected_attack;

    printf("\n-- CSB F0216 natural projectile source adapter --\n");
    memset(&projectile, 0, sizeof(projectile));
    projectile.ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile.projectileCategory = PROJECTILE_CATEGORY_MAGICAL;
    projectile.projectileSubtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
    projectile.kineticEnergy = 73;
    projectile.attack = 200;
    rng.seed = 0x216u;
    expected_seed = rng.seed;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_FMTOWNS_EN, 19u,
              PROJECTILE_RESULT_FLEW, &rng, &receipt) &&
              rng.seed == expected_seed && receipt.impactAttack == 0,
          "natural C14 free flight authenticates without consuming F0216 draws");

    attack = test_source_random(&expected_seed, 16);
    attack += test_source_random(&expected_seed, 16) + 10;
    attack *= 5; /* F20E MEDIA029 lightning branch. */
    attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
    attack += test_source_random(&expected_seed, (attack >> 1) + 1);
    attack += test_source_random(&expected_seed, 4);
    expected_attack = attack - (32 - (projectile.attack >> 3));
    if ((attack >> 1) > expected_attack) expected_attack = attack >> 1;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_FMTOWNS_EN, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION,
              &rng, &receipt) && receipt.impactAttack == expected_attack &&
              receipt.attackTypeCode == COMBAT_ATTACK_LIGHTNING &&
              rng.seed == expected_seed,
          "CSB legacy F0216 lightning formula and G0349 draw order match independent oracle");

    rng.seed = 0x217u;
    expected_seed = rng.seed;
    attack = test_source_random(&expected_seed, 16);
    attack += test_source_random(&expected_seed, 16) + 10;
    attack = (attack << 4) + projectile.kineticEnergy;
    attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
    attack += test_source_random(&expected_seed, (attack >> 1) + 1);
    attack += test_source_random(&expected_seed, 4);
    expected_attack = attack - (32 - (projectile.attack >> 3));
    if ((attack >> 1) > expected_attack) expected_attack = attack >> 1;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_AMIGA31_EN, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              receipt.impactAttack == expected_attack &&
              rng.seed == expected_seed,
          "CSB Amiga 3.1 MEDIA722 selects its newer lightning formula by variant");

    rng.seed = 0x218u;
    expected_seed = rng.seed;
    attack = test_source_random(&expected_seed, 16);
    attack += test_source_random(&expected_seed, 16) + 10;
    attack = (attack << 4) + projectile.kineticEnergy;
    attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
    attack += test_source_random(&expected_seed, (attack >> 1) + 1);
    attack += test_source_random(&expected_seed, 4);
    expected_attack = attack - (32 - (projectile.attack >> 3));
    if ((attack >> 1) > expected_attack) expected_attack = attack >> 1;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_AMIGA35_EN, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              receipt.impactAttack == expected_attack &&
              rng.seed == expected_seed,
          "CSB Amiga 3.5 MEDIA722 selects its newer lightning formula by variant");

    projectile.projectileSubtype = PROJECTILE_SUBTYPE_POISON_BOLT;
    projectile.kineticEnergy = 80;
    rng.seed = 0x216u;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_FMTOWNS_EN, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
              receipt.impactAttack == 6 &&
              receipt.poisonAttack == 80 && rng.seed == 0x216u,
          "CSB FMTowns MEDIA720 poison bolt uses its special return without draws");
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
              receipt.impactAttack == 1 && receipt.poisonAttack == 80 &&
              rng.seed == 0x216u,
          "CSB F20E MEDIA020 poison bolt retains its legacy return");
    projectile.projectileSubtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
    projectile.kineticEnergy = 73;
    projectile.attack = 200;
    projectile.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    projectile.reserved1 = 0xff82;
    rng.seed = 0x216u;
    expected_seed = rng.seed;
    attack = test_source_random(&expected_seed, 16);
    attack += test_source_random(&expected_seed, 16) + 10;
    attack *= 5; /* F20E MEDIA029 launcher-associated C15 Thing. */
    attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
    attack += test_source_random(&expected_seed, (attack >> 1) + 1);
    attack += test_source_random(&expected_seed, 4);
    expected_attack = attack - (32 - (projectile.attack >> 3));
    if ((attack >> 1) > expected_attack) expected_attack = attack >> 1;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              receipt.impactAttack == expected_attack &&
              receipt.attackTypeCode == COMBAT_ATTACK_LIGHTNING &&
              rng.seed == expected_seed,
          "C49 launcher lightning resolves F0216 from its exact C15 association");
    projectile.reserved1 = 0xff80;
    rng.seed = 0x216u;
    expected_seed = rng.seed;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              rng.seed == expected_seed,
          "launcher C15/subtype mismatch is rejected without consuming G0349");
    projectile.ownerKind = PROJECTILE_OWNER_CHAMPION;
    projectile.reserved1 = 0xff82;
    rng.seed = 0x216u;
    expected_seed = rng.seed;
    attack = test_source_random(&expected_seed, 16);
    attack += test_source_random(&expected_seed, 16) + 10;
    attack *= 5; /* Same F20E F0216 branch for a champion's C15. */
    attack = ((attack + projectile.kineticEnergy) >> 4) + 1;
    attack += test_source_random(&expected_seed, (attack >> 1) + 1);
    attack += test_source_random(&expected_seed, 4);
    expected_attack = attack - (32 - (projectile.attack >> 3));
    if ((attack >> 1) > expected_attack) expected_attack = attack >> 1;
    CHECK(csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              receipt.impactAttack == expected_attack &&
              receipt.attackTypeCode == COMBAT_ATTACK_LIGHTNING &&
              rng.seed == expected_seed,
          "champion C15 resolves through native F0216");
    projectile.reserved1 = 0xff80;
    rng.seed = 0x216u;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CHAMPION, &rng, &receipt) &&
              rng.seed == 0x216u,
          "champion C15/subtype mismatch does not consume G0349");
    projectile.ownerKind = PROJECTILE_OWNER_CREATURE;
    projectile.reserved1 = 0;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 0xffffu,
              PROJECTILE_RESULT_HIT_CREATURE,
              &rng, &receipt),
          "unbound C48/C49 event index rejects the temporary C14 source");
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_REFERENCE_I34_EN, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt),
          "reference-only CSB variant cannot select a product F0216 branch");
    projectile.projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source(
              &projectile, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt),
          "C04 DSA object projectiles are not misrouted into magical F0216");

    make_real_format_square_event_dungeon(
        &dungeon, dungeon_raw, sizeof(dungeon_raw));
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 82;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    test_put_le16(dungeon_raw, 82, THING_ENDOFLIST);
    dungeon_raw[84] = 5; /* Original C05 Weapon.Type, G0238 row 5. */
    memset(&projectile, 0, sizeof(projectile));
    projectile.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    projectile.projectileCategory = PROJECTILE_CATEGORY_KINETIC;
    projectile.projectileSubtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    projectile.reserved1 = (int16_t)(THING_TYPE_WEAPON << 10);
    projectile.kineticEnergy = 20;
    projectile.attack = 80;
    /* ReDMCSB G0238 row 5 (BOLT BLADE) is {Weight=30,
     * KineticEnergy=110}. MEDIA529 adds half F0140 weight; MEDIA722 adds it all. */
    for (size_t variant_index = 0;
         variant_index < sizeof(c05_variants) / sizeof(c05_variants[0]);
         ++variant_index) {
        const int weight = 30;
        const int kinetic_energy = 110;
        const int impact_weight = variant_index == 1 ? weight : weight >> 1;
        rng.seed = 0xC050u + (uint32_t)variant_index;
        expected_seed = rng.seed;
        attack = ((kinetic_energy + impact_weight +
                   projectile.kineticEnergy) >> 4) + 1;
        attack += test_source_random(&expected_seed, (attack >> 1) + 1);
        attack += test_source_random(&expected_seed, 4);
        expected_attack = attack >> 1;
        if (attack - (32 - (projectile.attack >> 3)) > expected_attack) {
            expected_attack = attack - (32 - (projectile.attack >> 3));
        }
        snprintf(c05_message, sizeof(c05_message),
                 "C49 C05 F0158/F0140/F0216 oracle matches %s",
                 c05_variant_names[variant_index]);
        CHECK(csb_v1_runtime_projectile_impact_f0216_for_source_in_dungeon(
                  &projectile, &dungeon, c05_variants[variant_index], 19u,
                  PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
                  receipt.impactAttack == expected_attack &&
                  receipt.attackTypeCode == COMBAT_ATTACK_BLUNT &&
                  rng.seed == expected_seed,
              c05_message);
    }
    dungeon.thing_data_bases[THING_TYPE_WEAPON] =
        (int)sizeof(dungeon_raw) - 2;
    rng.seed = 0xC050u;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source_in_dungeon(
              &projectile, &dungeon, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
              rng.seed == 0xC050u,
          "malformed C05 raw table fails closed before G0349");
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 82;
    projectile.reserved1 = (int16_t)((THING_TYPE_WEAPON << 10) | 1u);
    rng.seed = 0xC050u;
    CHECK(!csb_v1_runtime_projectile_impact_f0216_for_source_in_dungeon(
              &projectile, &dungeon, CSB_V1_VARIANT_ST_F20E, 19u,
              PROJECTILE_RESULT_HIT_CREATURE, &rng, &receipt) &&
              rng.seed == 0xC050u,
          "C05 association outside the authenticated dungeon table is rejected before G0349");
}

static void test_csb_f0213_fire_resistance_uses_resistances_nibble(void)
{
    struct DM1CreatureInfo_Compat creature_info;
    struct ExplosionInstance_Compat explosion;
    struct CellContentDigest_Compat digest;
    struct ExplosionTickResult_Compat burst;
    struct RngState_Compat rng;
    uint32_t expected_seed = 31459u;
    int expected_attack;
    int fire_resistance;

    printf("\n-- CSB F0213 fire resistance metadata field --\n");
    CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(
              CSB_CREATURE_TYPE_RED_DRAGON, &creature_info) == 1 &&
              creature_info.properties == 0xBFBC &&
              creature_info.resistances == 0x06CD &&
              ((creature_info.resistances >> 4) & 0x0f) == 12 &&
              ((creature_info.properties >> 12) & 0x0f) == 11,
          "Red Dragon G0243 fire resistance is M060 from Resistances[7:4], not Properties[15:12]");

    memset(&explosion, 0, sizeof(explosion));
    memset(&digest, 0, sizeof(digest));
    explosion.explosionType = C000_EXPLOSION_FIREBALL;
    explosion.attack = 255;
    digest.destHasCreatureGroup = 1;
    digest.destCreatureType = CSB_CREATURE_TYPE_RED_DRAGON;
    fire_resistance = (creature_info.resistances >> 4) & 0x0f;
    expected_attack = (explosion.attack >> 1) + 1;
    expected_attack += test_source_random(&expected_seed, expected_attack) + 1;
    expected_attack -= test_source_random(
        &expected_seed, (fire_resistance << 1) + 1);
    rng.seed = 31459u;
    CHECK(F0213_EXPLOSION_ComputeInitialBurst_Compat(
              &explosion, &digest, fire_resistance, &rng, &burst) &&
              burst.emittedCombatActionGroupCount == 1 &&
              burst.outActionGroup.rawAttackValue == expected_attack &&
              rng.seed == expected_seed,
          "F0213 uses M060 from G0243 Resistances and its source RNG draw");
}

static void test_csb_swamp_slime_creates_source_slime_thing(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int launched = 0;
    uint32_t candidate;

    printf("\n-- CSB Swamp Slime C14 source Thing --\n");
    for (candidate = 0; candidate < 256u && !launched; ++candidate) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_SWAMP_SLIME;
        profile.variant_id = CSB_V1_VARIANT_ST_F20E;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed =
            test_c38_seed_before_f0228(candidate);
        if (csb_v1_runtime_tick_v1(&profile) == 1 &&
            profile.projectiles.count == 1) {
            launched = 1;
        }
    }

    CHECK(launched,
          "Swamp Slime C38 reaches its ranged projectile branch for a source seed");
    CHECK(launched && profile.projectiles.count == 1 &&
              profile.projectiles.entries[0].ownerKind ==
                  PROJECTILE_OWNER_CREATURE &&
              profile.projectiles.entries[0].projectileCategory ==
                  PROJECTILE_CATEGORY_MAGICAL &&
              profile.projectiles.entries[0].projectileSubtype ==
                  PROJECTILE_SUBTYPE_SLIME &&
              profile.projectiles.entries[0].poisonAttack > 0,
          "Swamp Slime maps to encoded SLIME 0xFF81, not POISON_BOLT 0xFF86");
}

static void test_csb_swamp_slime_c49_poison_effect(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_EventQueue_V1 projectile_only_queue;
    struct DM1_Event_V1 first_move;
    uint8_t raw[160];
    uint32_t candidate;
    uint32_t hit_time = 0;
    uint16_t expected_poison_attack = 0;
    int launched = 0;
    int impacted = 0;
    int poison_applied = 0;
    int poison_missed = 0;

    printf("\n-- CSB Swamp Slime F0217 champion poison --\n");
    for (candidate = 0; candidate < 256u &&
         !(poison_applied && poison_missed); ++candidate) {
        int move_index;
        int tick;
        int reached_party = 0;
        int current_impact = 0;

        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_SWAMP_SLIME;
        /* CHAMPION.ActionDefense is signed. A negative source modifier
         * must not become a 65526-point shield on the C49 impact path. */
        profile.party_state.Champions[0].ActionDefense = (uint16_t)(int16_t)-10;
        profile.variant_id = CSB_V1_VARIANT_ST_F20E;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed =
            test_c38_seed_before_f0228(candidate);
        if (csb_v1_runtime_tick_v1(&profile) != 1 ||
            profile.projectiles.count != 1 ||
            profile.projectiles.entries[0].projectileSubtype !=
                PROJECTILE_SUBTYPE_SLIME) {
            continue;
        }
        launched = 1;
        move_index = find_queued_event_type(
            &profile, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS);
        if (move_index < 0) continue;
        first_move = profile.timeline_queue.events[move_index];
        if (!dm1v1_event_queue_init(
                &projectile_only_queue, profile.game_time) ||
            dm1v1_event_add(&projectile_only_queue, &first_move) != 0) {
            continue;
        }
        profile.timeline_queue = projectile_only_queue;

        for (tick = 0; tick < 8 &&
             profile.projectiles.entries[0].mapY != 2; ++tick) {
            struct ProjectileInstance_Compat *projectile =
                &profile.projectiles.entries[0];
            profile.party_state.Champions[0].Cell =
                (uint8_t)((projectile->cell + 2) & 3);
            if (csb_v1_runtime_tick_v1(&profile) != 1) break;
        }
        reached_party = profile.projectiles.entries[0].mapY == 2;
        if (!reached_party ||
            count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 0) {
            continue;
        }

        profile.party_state.Champions[0].Cell =
            (uint8_t)profile.projectiles.entries[0].cell;
        for (tick = 0; tick < 4; ++tick) {
            const struct ProjectileInstance_Compat *projectile =
                &profile.projectiles.entries[0];
            const int expected_slot = projectile->slotIndex;
            const int expected_map = projectile->mapIndex;
            const int expected_x = projectile->mapX;
            const int expected_y = projectile->mapY;
            const int expected_cell = projectile->cell;
            uint32_t expected_seed = profile.csbwin_random_seed;
            int dispatch_index;

            expected_poison_attack = (uint16_t)(
                test_source_random(&expected_seed, 16) + 10);
            hit_time = profile.game_time;
            if (csb_v1_runtime_tick_v1(&profile) != 1) break;
            for (dispatch_index = 0;
                 dispatch_index < profile.last_timeline_dispatch.count;
                 ++dispatch_index) {
                const struct DM1_DispatchRecord_V1 *record =
                    &profile.last_timeline_dispatch.records[dispatch_index];
                if (record->eventType == DM1_EVENT_MOVE_PROJECTILE &&
                    record->aux0 == expected_slot &&
                    record->mapIndex == expected_map &&
                    record->mapX == expected_x &&
                    record->mapY == expected_y &&
                    record->cell == expected_cell) {
                    current_impact = 1;
                    break;
                }
            }
            if (current_impact) break;
        }
        if (!current_impact) continue;
        impacted = 1;
        if (profile.party_state.Champions[0].PoisonDose > 0) {
            int poison_event = find_queued_event_type(
                &profile, DM1_EVENT_POISON_CHAMPION);
            poison_applied = 1;
            CHECK(poison_event >= 0,
                  "successful F0217 poison chance enqueues a C75 event");
            if (poison_event >= 0) {
                const struct DM1_Event_V1 *event =
                    &profile.timeline_queue.events[poison_event];
                CHECK(profile.party_state.Champions[0].PoisonDose ==
                          expected_poison_attack,
                      "F0216 SLIME poison uses its first M003(16) draw plus ten");
                CHECK(profile.party_state.Champions[0].PoisonEventCount == 1u &&
                          DM1_MAP_TIME_TIME(event->map_time) == hit_time + 36u &&
                          event->priority == 0u &&
                          (((unsigned)event->b_mapX << 8) | event->b_mapY) ==
                              (unsigned)(expected_poison_attack - 1u) &&
                          profile.csbwin_poison_event_attack[poison_event] ==
                              expected_poison_attack - 1u,
                      "F0217 poison chance schedules the authentic C75 continuation");
            }
        } else {
            poison_missed = 1;
            CHECK(profile.party_state.Champions[0].PoisonEventCount == 0u &&
                      find_queued_event_type(
                          &profile, DM1_EVENT_POISON_CHAMPION) < 0,
                  "failed F0217 M005 poison chance leaves no C75 event");
        }
    }
    CHECK(launched,
          "Swamp Slime C04 naturally creates the source SLIME projectile");
    CHECK(impacted,
          "Swamp Slime C14 reaches the party and resolves its C49 impact");
    CHECK(poison_applied,
          "F0217 applies F0322 poison for a successful source chance");
    CHECK(poison_missed,
          "F0217 preserves the no-poison branch when M005 returns zero");
}

static void test_c38_attack_event_runs_while_group_approaches(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 while group approaches --\n");

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 7u));
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(25u);

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 event dispatches for a group already in C7 approach");
    CHECK(profile.projectiles.count == 1 &&
              profile.projectiles.entries[0].projectileSubtype ==
                  PROJECTILE_SUBTYPE_FIREBALL,
          "C7 approach does not discard a valid source C38 attack");
}

static void test_c38_fleeing_group_uses_c5_flee_path(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 fleeing group --\n");

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    /* F0267 inserts the moved group into the trailing THING_NONE slot in the
     * square-first-THING table. Give this fixture the one spare slot that
     * the source movement transaction requires. */
    dungeon.square_first_thing_count = 2;
    test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 5u));
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0xc4e8e706u;
    queue_future_creature_event(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1, 1, profile.game_time + 5u);
    {
        int c38_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        CHECK(c38_index >= 0,
              "C38 flee fixture exposes its source behavior event");
        if (c38_index >= 0)
            profile.timeline_queue.events[c38_index].c_effect = 1u;
    }

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 fleeing group dispatches through the C5 behavior path");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1) !=
              (int)(4u << 10) &&
              csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 0) ==
                  (int)(4u << 10),
          "C5 creature flees north from the adjacent visible party");
    CHECK((test_get_le16(raw, 96) & 0x000fu) == 5u &&
              profile.projectiles.count == 0 &&
              profile.party_state.Champions[0].CurrentHealth == 500,
          "C5 flee preserves behavior without attacking the party");
    CHECK(find_queued_event_type(
              &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) >= 0,
          "C38 singleton flee skips F0182 and preserves queued reactions");
    {
        int event_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_ASPECT_GROUP);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].c_effect > 0u &&
                  profile.timeline_queue.events[event_index].b_mapX == 1 &&
                  profile.timeline_queue.events[event_index].b_mapY == 0,
              "C5 F0208 splits the next aspect boundary from the behavior deadline at the flee destination");
    }

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    dungeon.square_first_thing_count = 2;
    test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 5u));
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0xc4e8e706u;
    {
        int event_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        CHECK(event_index >= 0,
              "C37 flee fixture exposes its source group event");
        if (event_index >= 0)
            profile.timeline_queue.events[event_index].type =
                DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    }
    queue_future_creature_event(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1, 1, profile.game_time + 5u);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 fleeing group dispatches through the C5 behavior path");
    CHECK(find_queued_event_type(
              &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) >= 0,
          "C37 C5 flee preserves queued C29 reactions because F0182 is C38-only");
    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    dungeon.square_first_thing_count = 2;
    test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 0x25u));
    test_put_le16(raw, 90, 39u);
    queue_future_creature_event(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1, 1, profile.game_time + 5u);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              find_queued_event_type(
                  &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) < 0,
          "C38 multi-creature flee calls F0182 and deletes queued reactions");


}

/* F0228 handles coincident coordinates by choosing south and drawing
 * a secondary direction. F0209 C5 then flees north from its own home. */
static void test_c5_flee_from_coincident_target(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int seed;
    int moved_north = 0;
    int tested = 0;

    for (seed = 0; seed < 128; ++seed) {
        uint32_t rng = (uint32_t)seed;
        int event_index;
        rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
        rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
        if (((rng >> 8) & 1u) != 0u) continue; /* Last-seen branch. */
        ++tested;
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        dungeon.square_first_thing_count = 2;
        test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
        test_put_le16(raw, 96,
                      (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 5u));
        profile.csbwin_character_tail_invisible = 1u;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = (uint32_t)seed;
        profile.active_group_state_count = 1u;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 1;
        profile.active_group_state[0].map_y = 1;
        profile.active_group_state[0].home_map_x = 1;
        profile.active_group_state[0].home_map_y = 1;
        profile.active_group_state[0].target_map_x = 1;
        profile.active_group_state[0].target_map_y = 1;
        profile.active_group_state[0].delay_fleeing_from_target = 20u;
        profile.active_group_state[0].last_move_time = profile.game_time - 127u;
        event_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        if (event_index < 0) continue;
        profile.timeline_queue.events[event_index].c_effect = 1u;
        if (csb_v1_runtime_tick_v1(&profile) == 1 &&
            csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 0) ==
                (int)(4u << 10)) ++moved_north;
    }
    CHECK(tested > 0 && moved_north == tested,
          "C5 flees north when its selected target is its current square");
}

/* F0209 C5 uses the secondary direction most recently published by
 * F0228 for the chosen flee target, not the earlier party direction. */
static void test_c5_flee_uses_target_secondary_direction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int seed;
    int mismatches = 0;

    for (seed = 0; seed < 128; ++seed) {
        uint32_t rng;
        int expected_x;
        int event_index;
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        dungeon.square_first_thing_count = 2;
        test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
        test_put_le16(raw, 96,
                      (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 5u));
        raw[real_format_square_offset(1, 2)] = 0u; /* South is a wall. */
        profile.party_x = 0;
        profile.party_y = 0;
        profile.csbwin_character_tail_invisible = 1u;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = (uint32_t)seed;
        profile.active_group_state_count = 1u;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 1;
        profile.active_group_state[0].map_y = 1;
        profile.active_group_state[0].home_map_x = 1;
        profile.active_group_state[0].home_map_y = 0;
        profile.active_group_state[0].target_map_x = 1;
        profile.active_group_state[0].target_map_y = 0;
        profile.active_group_state[0].delay_fleeing_from_target = 20u;
        profile.active_group_state[0].last_move_time = profile.game_time - 127u;
        /* First F0228 points toward the party, the flee branch draws once,
         * then F0228 toward the north target chooses east or west.
         * C5 reverses that secondary direction. */
        rng = (uint32_t)seed;
        rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
        rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
        if (((rng >> 8) & 1u) != 0u) continue; /* Last-seen branch. */
        rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
        expected_x = (((rng >> 8) & 2u) != 0u) ? 2 : 0;
        event_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        if (event_index < 0) { ++mismatches; continue; }
        profile.timeline_queue.events[event_index].c_effect = 1u;
        if (csb_v1_runtime_tick_v1(&profile) != 1 ||
            (profile.active_group_state[0].directions & 3u) !=
                (unsigned)(expected_x == 0 ? 3 : 1)) ++mismatches;
    }
    CHECK(mismatches == 0,
          "C5 blocked primary uses the reversed F0228 target secondary");
}

/* F0209's hidden-party home branch jumps to the ordinary walk-toward
 * label, whereas the last-seen branch reverses F0228 to flee. */
static void test_c5_hidden_party_walks_toward_home(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int event_index;

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    dungeon.square_first_thing_count = 2;
    test_put_le16(raw, dungeon.square_first_thing_base + 2, 0xffffu);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 5u));
    profile.party_x = 2;
    profile.party_y = 1;
    profile.csbwin_character_tail_invisible = 1u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0u;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].home_map_x = 1;
    profile.active_group_state[0].home_map_y = 0;
    profile.active_group_state[0].target_map_x = 0;
    profile.active_group_state[0].target_map_y = 1;
    profile.active_group_state[0].delay_fleeing_from_target = 20u;
    profile.active_group_state[0].last_move_time = profile.game_time - 127u;
    event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    CHECK(event_index >= 0, "C5 home fixture has a behavior event");
    if (event_index < 0) return;
    profile.timeline_queue.events[event_index].c_effect = 1u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C5 home fixture dispatches the behavior event");
    CHECK(profile.active_group_state[0].map_x == 1 &&
              profile.active_group_state[0].map_y == 0,
          "C5 hidden-party home branch walks toward home");
    CHECK(profile.active_group_state[0].home_map_x == 1 &&
              profile.active_group_state[0].home_map_y == 0,
          "C5 movement retains the F0183 home square");
}

/* F0209 reaches T0209073 when a hidden party's last-seen target
 * has been reached. It chooses a wander facing and requeues C37. */
static void test_c7_reached_hidden_target_requeues_wander(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    uint32_t rng;
    unsigned expected_direction;
    int event_index;

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    test_put_le16(raw, 96,
                  (uint16_t)((test_get_le16(raw, 96) & 0xfff0u) | 7u));
    profile.csbwin_character_tail_invisible = 1u;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0u;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].target_map_x = 1;
    profile.active_group_state[0].target_map_y = 1;
    profile.active_group_state[0].directions = 0u;
    rng = UINT32_C(11); /* F0209 initial F0228 toward the party. */
    rng = rng * UINT32_C(0xbb40e62d) + UINT32_C(11);
    expected_direction = (rng >> 8) & 3u; /* M004 at T0209073. */
    event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    CHECK(event_index >= 0, "C7 reached-target fixture has a behavior event");
    if (event_index < 0) return;
    profile.timeline_queue.events[event_index].type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C7 reached-target fixture dispatches");
    CHECK((test_get_le16(raw, 96) & 0x000fu) == 0u &&
              (profile.active_group_state[0].directions & 3u) == expected_direction,
          "C7 reached target turns to a source-random wander direction");
    CHECK(find_queued_group_boundary(&profile) >= 0,
          "C7 reached target requeues its C37 behavior");
}

static void test_c38_source_projectile_random_branches(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    int saw_vexirk_fireball = 0;
    int saw_vexirk_harm = 0;
    int saw_vexirk_lightning = 0;
    int saw_vexirk_poison_cloud = 0;
    int saw_vexirk_zo_spell = 0;
    int saw_zytaz_fireball = 0;
    int saw_zytaz_poison_cloud = 0;
    uint32_t seed;

    printf("\n-- CSB C38 source projectile random branches --\n");
    for (seed = 1; seed <= 2048u &&
                    !(saw_vexirk_fireball && saw_vexirk_harm &&
                      saw_vexirk_lightning && saw_vexirk_poison_cloud &&
                      saw_vexirk_zo_spell); ++seed) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_VEXIRK;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed;
        (void)csb_v1_runtime_tick_v1(&profile);
        if (profile.projectiles.count == 0) continue;
        if (profile.projectiles.entries[0].projectileSubtype ==
            PROJECTILE_SUBTYPE_FIREBALL) {
            saw_vexirk_fireball = 1;
        } else if (profile.projectiles.entries[0].projectileSubtype ==
                   PROJECTILE_SUBTYPE_HARM_NON_MATERIAL) {
            saw_vexirk_harm = 1;
        } else if (profile.projectiles.entries[0].projectileSubtype ==
                   PROJECTILE_SUBTYPE_LIGHTNING_BOLT) {
            saw_vexirk_lightning = 1;
        } else if (profile.projectiles.entries[0].projectileSubtype ==
                   PROJECTILE_SUBTYPE_POISON_CLOUD) {
            saw_vexirk_poison_cloud = 1;
        } else if (profile.projectiles.entries[0].projectileSubtype ==
                   PROJECTILE_SUBTYPE_OPEN_DOOR) {
            saw_vexirk_zo_spell = 1;
        }
    }
    CHECK(saw_vexirk_fireball && saw_vexirk_harm &&
              saw_vexirk_lightning && saw_vexirk_poison_cloud &&
              saw_vexirk_zo_spell,
          "Vexirk M005/M004 selects all five source projectile outcomes");

    for (seed = 1; seed <= 512u &&
                    !(saw_zytaz_fireball && saw_zytaz_poison_cloud); ++seed) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_ZYTAZ;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed;
        (void)csb_v1_runtime_tick_v1(&profile);
        if (profile.projectiles.count == 0) continue;
        if (profile.projectiles.entries[0].projectileSubtype ==
            PROJECTILE_SUBTYPE_FIREBALL) {
            saw_zytaz_fireball = 1;
        } else if (profile.projectiles.entries[0].projectileSubtype ==
                   PROJECTILE_SUBTYPE_POISON_CLOUD) {
            saw_zytaz_poison_cloud = 1;
        }
    }
    CHECK(saw_zytaz_fireball && saw_zytaz_poison_cloud,
          "Zytaz M005 selects Poison Cloud on true and Fireball on false");
}

static void test_c38_media720_diagonal_ranged_attack(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    uint32_t seed;
    int found = 0;
    int expected_direction = -1;

    printf("\n-- CSB C38 MEDIA720 diagonal ranged attack --\n");
    for (seed = 1; seed <= 2048u && !found; ++seed) {
        struct RngState_Compat expected_rng;
        int secondary_direction;

        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_WIZARD_EYE;
        profile.party_x = 2;
        profile.party_y = 2; /* Diagonal at Manhattan distance two. */
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN; /* MEDIA720 */
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed;
        expected_rng.seed = seed;
        if (!F0228_DM1_GROUP_GetDirectionsWhereDestinationIsVisibleFromSource_Compat(
                1, 1, 2, 2, &expected_rng,
                &expected_direction, &secondary_direction)) {
            continue;
        }
        (void)csb_v1_runtime_tick_v1(&profile);
        if (profile.projectiles.count > 0) found = 1;
    }
    CHECK(found,
          "MEDIA720 diagonal C38 can pass its source one-in-eight ranged gate");
    CHECK(found && profile.projectiles.entries[0].direction ==
                       (expected_direction & 3),
          "diagonal C14 uses the F0228-selected primary direction");
    CHECK(found && profile.party_state.Champions[0].CurrentHealth == 500,
          "diagonal ranged C38 launches a projectile instead of immediate melee");

    if (found) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = CSB_CREATURE_TYPE_WIZARD_EYE;
        profile.party_x = 2;
        profile.party_y = 2;
        profile.variant_id = CSB_V1_VARIANT_ST20_EN; /* Not MEDIA720. */
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = seed - 1u;
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  profile.projectiles.count == 0 &&
                  profile.party_state.Champions[0].CurrentHealth == 500 &&
                  (test_get_le16(raw, 96) & 0x000Fu) == 7u,
              "non-MEDIA720 diagonal C38 returns to C7 without a projectile");
    }
}

static void test_c38_updates_only_attacking_creature_direction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1_TickDispatchResult_V1 dispatch;
    uint8_t raw[256];
    uint16_t directions;
    int i;

    printf("\n-- CSB C38 per-creature direction writeback --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 5u;     /* Ruster: ordinary non-Giggler C38 path. */
    raw[87] = 0x04u;  /* creature 0 cell 0, creature 1 cell 1. */
    test_put_le16(raw, 88, 500u);
    test_put_le16(raw, 90, 500u);
    test_put_le16(raw, 96, (uint16_t)((1u << 5) | 6u)); /* two C6 creatures */

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_seed = 0xC5B10744u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.party_state.Champions[0].MaximumHealth = 500;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 1;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    /* The party moved since the previous sighting. F0209 refreshes the
     * target even when this creature must turn before attacking. */
    profile.active_group_state[0].target_map_x = 3;
    profile.active_group_state[0].target_map_y = 3;
    profile.active_group_state[0].cells = 0x04u;
    profile.active_group_state[0].directions =
        (uint16_t)((2u << 0) | (1u << 2) | (2u << 4) | (3u << 6));

    /* ReDMCSB F0207 maps creature 1's cell through the primary attack
     * direction before F0286 orders champion cells. Make the C04 Slot high
     * byte disagree with ACTIVE_GROUP.Cells so reading the wrong raw byte
     * cannot accidentally pass this target-selection check. */
    test_put_le16(raw, 84, 0x02feu);
    profile.champion_count = 2;
    profile.party_state.ChampionCount = 2;
    profile.party_state.Champions[0].Cell = 1;
    profile.party_state.Champions[1] = profile.party_state.Champions[0];
    profile.party_state.Champions[1].Cell = 2;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    for (i = 0; i < 4096; ++i) {
        if (expected_c38_shared_combat_damage(
                &profile.party_state.Champions[0], 0, (uint32_t)i + 2u,
                1, 1, 5, 1, NULL, NULL) > 0) {
            profile.game_time = (uint32_t)i;
            profile.timeline_queue.gameTick = (uint32_t)i;
            break;
        }
    }
    CHECK(i < 4096,
          "C38 cell-target fixture finds a deterministic hit seed");

    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1,
        1,
        1,
        0u);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 creature-1 direction fixture dispatches on the current tick");
    CHECK(csb_v1_runtime_get_last_timeline_dispatch(&profile, &dispatch) == 1 &&
              dispatch.count == 1 &&
              dispatch.records[0].eventType ==
                  DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1,
          "C38 creature-1 direction fixture records the creature event");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500 &&
              profile.party_state.Champions[1].CurrentHealth == 500,
          "misfacing C38 turns without damaging a champion");
    CHECK(profile.active_group_state[0].target_map_x == 1 &&
              profile.active_group_state[0].target_map_y == 2,
          "visible C38 refreshes the last-seen party before turning");
    directions = profile.active_group_state[0].directions;
    CHECK((directions & 0x0003u) == 2u &&
              ((directions >> 2) & 0x0003u) == 2u &&
              ((directions >> 4) & 0x0003u) == 2u &&
              ((directions >> 6) & 0x0003u) == 3u,
          "misfacing C38 turns only the selected creature direction slot");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "misfacing C38 retries after its source two-tick turn delay");
    CHECK(profile.party_state.Champions[0].CurrentHealth < 500 &&
              profile.party_state.Champions[1].CurrentHealth == 500,
          "C38 maps active creature cell to its source-ordered champion target");
}

/* GROUP.C F0207 MEDIA722 falls back to M542 when a casting creature
 * has no attack sound. F31 has no fallback; Slime suppresses it explicitly. */
static void test_csb_f0207_projectile_sound_fallback(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA31_MULTI,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_AMIGA35_MULTI,
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA,
        CSB_V1_VARIANT_ST21_EN
    };
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int slime = 0; slime < 2; ++slime) {
            int launched = 0;
            for (uint32_t seed = 1; seed <= 128u && !launched; ++seed) {
                CSB_V1_RuntimeProfile p;
                CSB_V1_DungeonData dungeon;
                uint8_t raw[160];
                make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 41u);
                raw[86] = slime ? CSB_CREATURE_TYPE_SWAMP_SLIME : CSB_CREATURE_TYPE_WIZARD_EYE;
                p.variant_id = variants[v];
                p.csbwin_random_seed = seed;
                p.csbwin_random_seed_valid = 1;
                (void)csb_v1_runtime_tick_v1(&p);
                if (!p.projectiles.count) continue;
                launched = 1;
                if (v < 4 && !slime) {
                    CHECK(p.audio_runtime.totalRequests == 1u &&
                          p.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_SPELL,
                          "Amiga F0207 uses M542 for a silent-attack caster");
                } else {
                    CHECK(p.audio_runtime.totalRequests == 0u,
                          "F0207 omits the fallback for Slime and non-MEDIA722 editions");
                }
            }
            CHECK(launched, "F0207 sound fixture launches its source projectile");
        }
    }
}

/* F0205 opposite turns consume M006 from G0349 after F0228's
 * cardinal-direction draw. A second creature keeps the party visible while
 * creature zero faces away, without the lone-creature shuffle draw. */
static void test_csb_f0205_opposite_turn_shared_rng(void)
{
    for (uint32_t seed = 0; seed < 16u; ++seed) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[160];
        uint32_t first = seed * UINT32_C(0xbb40e62d) + 11u;
        uint32_t second = first * UINT32_C(0xbb40e62d) + 11u;
        int direction = (2 + 1 + ((second >> 8) & 2u)) & 3;
        make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 41u);
        raw[86] = 9u; /* Mummy, no side attack. */
        raw[87] = 0x04u;
        test_put_le16(raw, 90, 500u);
        test_put_le16(raw, 96, (1u << 5) | 6u);
        p.csbwin_random_seed = seed;
        p.csbwin_random_seed_valid = 1;
        p.active_group_state_count = 1;
        p.active_group_state[0].valid = 1;
        p.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        p.active_group_state[0].map_index = 0;
        p.active_group_state[0].map_x = 1;
        p.active_group_state[0].map_y = 1;
        p.active_group_state[0].cells = 0x04u;
        p.active_group_state[0].directions = 2u << 2;
        CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
              (p.active_group_state[0].directions & 3u) == (unsigned)direction &&
              p.csbwin_random_seed == second,
              "F0205 opposite turn consumes one shared source random draw");
    }
}

static void test_c38_no_champion_schedules_next_behavior(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    make_c38_giggler_steal_fixture(
        &profile, &dungeon, raw, sizeof(raw), 41u);
    raw[86] = 17u; /* Giant Wasp, adjacent and facing the party. */
    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.csbwin_last_monster_attack_time = UINT32_MAX;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(25u);

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 no-target fixture dispatches");
    CHECK(profile.csbwin_last_monster_attack_time == 41u,
          "F0207 is entered before the missing target is detected");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 0 &&
              !(profile.active_group_state[0].aspect[0] & 0x80u),
          "F0207 without a target uses F0179(false)");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0) +
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1,
          "F0209 schedules a continuation even when F0207 finds no champion");
}

static void test_c33_adjacent_approach_enters_attack(void)
{
    for (int facing = 0; facing <= 1; ++facing) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        struct DM1CreatureInfo_Compat info;
        uint8_t raw[160];
        int aspect, behavior;
        uint32_t next_behavior;
        make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 41u);
        dm1v1_event_queue_init(&p.timeline_queue, 41u);
        raw[86] = 17u;
        test_put_le16(raw, 96, (uint16_t)((1u << 8) | (1u << 5) | 7u));
        p.active_group_state_count = 1;
        p.active_group_state[0].valid = 1;
        p.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        p.active_group_state[0].map_index = 0;
        p.active_group_state[0].map_x = 1;
        p.active_group_state[0].map_y = 1;
        p.active_group_state[0].cells = 0xffu;
        /* Creature 1 sees the party, so creature 0 may turn even
         * when it initially faces away. */
        p.active_group_state[0].directions = (uint16_t)(8u | (facing ? 2u : 0u));
        test_put_le16(raw, 90, 39u);
        p.csbwin_random_seed = test_c38_seed_before_f0228(25u);
        queue_square_event(&p, DM1_EVENT_UPDATE_ASPECT_CREATURE_0, 9, 1, 1);

        CHECK(csb_v1_runtime_tick_v1(&p) == 1, "adjacent C33 dispatches");
        CHECK((test_get_le16(raw, 96) & 15u) == 6u &&
                  p.active_group_state[0].target_map_x == 1 &&
                  p.active_group_state[0].target_map_y == 2,
              "adjacent visible C7 becomes C6 with the party target");
        CHECK((p.active_group_state[0].directions & 3u) ==
                  (facing ? 2u : 1u) ||
                  (!facing && (p.active_group_state[0].directions & 3u) == 3u),
              "C7 attack turns an opposite-facing creature one step");
        aspect = find_queued_event_type(&p, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
        behavior = find_queued_event_type(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        CHECK((aspect >= 0) != (behavior >= 0),
              "C7 to C6 schedules the creature's next C38/C33");
        if (aspect >= 0 || behavior >= 0) {
            const struct DM1_Event_V1 *e =
                &p.timeline_queue.events[aspect >= 0 ? aspect : behavior];
            next_behavior = DM1_MAP_TIME_TIME(e->map_time) +
                (aspect >= 0 ? e->c_effect : 0u);
            CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(17, &info) &&
                      next_behavior >= 41u + (uint32_t)(facing ? 1 : 2) &&
                      next_behavior <= 41u + (uint32_t)(facing ? 1 : 5) +
                          (uint32_t)((info.attackTicks >> 1) + 3),
                  "C7 to C6 preserves turn delay and bounded remaining ticks");
        }
    }
}

static void test_c33_approach_retains_behavior_timer(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1CreatureInfo_Compat info;
    uint8_t raw[160];

    for (int far = 0; far <= 1; ++far) {
        make_c38_giggler_steal_fixture(
            &profile, &dungeon, raw, sizeof(raw), 41u);
        dm1v1_event_queue_init(&profile.timeline_queue, 41u);
        raw[86] = 17u; /* Giant Wasp */
        test_put_le16(raw, 96, (uint16_t)((1u << 8) | 7u));
        profile.party_x = far ? 5 : 0;
        profile.party_y = far ? 1 : 2;
        if (far) dungeon.level_widths[0] = 6;
        profile.active_group_state_count = 1;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 1;
        profile.active_group_state[0].map_y = 1;
        profile.active_group_state[0].cells = 0xffu;
        profile.active_group_state[0].directions = far ? 1u : 2u;
        profile.active_group_state[0].target_map_x = 2;
        profile.active_group_state[0].target_map_y = 0;
        profile.csbwin_random_seed = test_c38_seed_before_f0228(25u);
        queue_square_event(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0, 9, 1, 1);

        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C33 approach event dispatches");
        int a = find_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
        int b = find_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        CHECK((a >= 0) != (b >= 0),
              "C33 retains one C33/C38 continuation after C6 changes to C7");
        if (!far) {
            CHECK(profile.active_group_state[0].target_map_x == 0 &&
                      profile.active_group_state[0].target_map_y == 2,
                  "C33 refreshes visible party coordinates for C7");
        } else if (a >= 0 || b >= 0) {
            const struct DM1_Event_V1 *event =
                &profile.timeline_queue.events[a >= 0 ? a : b];
            CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(17, &info) &&
                      DM1_MAP_TIME_TIME(event->map_time) ==
                          41u + (uint32_t)((info.animationTicks >> 4) & 15),
                  "distant C33 uses M063 without updating the aspect");
        }
    }
}

static void test_c38_turn_preserves_aspect_deadline(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[160];
    int event;

    make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 41u);
    dm1v1_event_queue_init(&p.timeline_queue, 41u);
    raw[86] = 17u;
    test_put_le16(raw, 90, 39u);
    test_put_le16(raw, 96, (uint16_t)((1u << 8) | (1u << 5) | 6u));
    p.active_group_state_count = 1;
    p.active_group_state[0].valid = 1;
    p.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    p.active_group_state[0].map_index = 0;
    p.active_group_state[0].map_x = 1;
    p.active_group_state[0].map_y = 1;
    p.active_group_state[0].cells = 0xffu;
    /* Creature 1 sees south; creature 0 initially faces north. */
    p.active_group_state[0].directions = 8u;
    p.csbwin_random_seed = test_c38_seed_before_f0228(25u);
    p.csbwin_last_monster_attack_time = UINT32_MAX;
    queue_square_event(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 7, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&p) == 1, "C38 group-visible turn dispatches");
    CHECK(p.csbwin_last_monster_attack_time == UINT32_MAX &&
              ((p.active_group_state[0].directions & 3u) == 1u ||
               (p.active_group_state[0].directions & 3u) == 3u),
          "C38 turns the unseen creature without attacking");
    event = find_queued_event_type(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
    CHECK(event >= 0 &&
              DM1_MAP_TIME_TIME(p.timeline_queue.events[event].map_time) == 43u &&
              p.timeline_queue.events[event].c_effect == 7u,
          "C38 turn retains the next aspect deadline through F0208");
}

static void test_c38_preserves_remaining_aspect_ticks(void)
{
    for (int attacking = 0; attacking <= 1; ++attacking) {
        uint32_t aspect_time[2] = { 0, 0 }, behavior_time[2] = { 0, 0 };
        for (int carry = 0; carry <= 1; ++carry) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData d;
            uint8_t raw[160];
            int a, b;
            make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 41u);
            dm1v1_event_queue_init(&p.timeline_queue, 41u);
            raw[86] = 17u;
            p.active_group_state_count = 1;
            p.active_group_state[0].valid = 1;
            p.active_group_state[0].group_thing = (uint16_t)(4u << 10);
            p.active_group_state[0].map_index = 0;
            p.active_group_state[0].map_x = 1;
            p.active_group_state[0].map_y = 1;
            p.active_group_state[0].cells = 0xffu;
            p.active_group_state[0].directions = 2u;
            p.active_group_state[0].aspect[0] = attacking ? 0x80u : 0u;
            p.csbwin_random_seed = test_c38_seed_before_f0228(25u);
            p.csbwin_last_monster_attack_time = UINT32_MAX;
            queue_square_event(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
                               carry ? 7 : 0, 1, 1);
            CHECK(csb_v1_runtime_tick_v1(&p) == 1, "C38 carry fixture dispatches");
            CHECK((p.csbwin_last_monster_attack_time == UINT32_MAX) == attacking,
                  "C38 carry fixture reaches the intended attack phase");
            a = find_queued_event_type(&p, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
            b = find_queued_event_type(&p, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
            CHECK((a >= 0) != (b >= 0), "C38 retains one next event");
            if (a >= 0 || b >= 0) {
                const struct DM1_Event_V1 *e = &p.timeline_queue.events[a >= 0 ? a : b];
                uint32_t time = DM1_MAP_TIME_TIME(e->map_time);
                aspect_time[carry] = time + (b >= 0 ? e->c_effect : 0u);
                behavior_time[carry] = time + (a >= 0 ? e->c_effect : 0u);
            }
        }
        CHECK(aspect_time[1] == aspect_time[0] + 7u &&
                  behavior_time[1] == behavior_time[0],
              "F0209 carries C38 ticks into aspect time without delaying behavior");
    }
}

/* GROUP.C F0179:235-243 toggles animated armour's attack bitmap and
 * requests M563. DEFS.H assigns M563=16 on Atari ST and 13 on F31. */
static void test_csb_f0179_animated_armour_sound_edition(void)
{
    int found = 0;
    for (unsigned seed = 0; seed < 32 && !found; ++seed) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint8_t raw[160];
        make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
        d.square_first_thing_base = 66;
        d.square_first_thing_count = 1;
        d.thing_data_bases[4] = 82;
        d.thing_type_counts[4] = 1;
        raw[real_format_square_offset(1, 1)] = 0x30;
        test_put_le16(raw, 62, 0);
        test_put_le16(raw, 66, 0x1000);
        test_put_le16(raw, 82, 0xfffe);
        test_put_le16(raw, 84, 0xfffe);
        raw[86] = 18;
        raw[87] = 0xff;
        test_put_le16(raw, 88, 100);
        test_put_le16(raw, 96, 6);
        csb_v1_runtime_init(&p, NULL);
        p.chaos_magic.magic_initialized = 1;
        p.variant_id = CSB_V1_VARIANT_ST21_EN;
        p.dungeon_handle = &d;
        p.party_x = 1;
        p.party_y = 2;
        p.party_state_valid = 1;
        p.party_state.ChampionCount = 1;
        p.champion_count = 1;
        p.party_state.Champions[0].CurrentHealth = 100;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = seed;
        p.active_group_state_count = 1;
        p.active_group_state[0].valid = 1;
        p.active_group_state[0].group_thing = 0x1000;
        p.active_group_state[0].map_index = 0;
        p.active_group_state[0].map_x = 1;
        p.active_group_state[0].map_y = 1;
        p.active_group_state[0].cells = 0xff;
        p.active_group_state[0].directions = 2;
        p.active_group_state[0].aspect[0] = 0x80;
        queue_square_event(&p, DM1_EVENT_UPDATE_ASPECT_CREATURE_0, 0, 1, 1);
        (void)csb_v1_runtime_tick_v1(&p);
        if (p.audio_runtime.totalRequests) {
            found = 1;
            CHECK(p.audio_runtime.pendingSoundIndex == 16 ||
                      p.audio_runtime.lastPlayedSoundIndex == 16,
                  "F0179 requests Atari M563=16 for animated armour");
        }
        p.dungeon_handle = NULL;
        csb_v1_runtime_cleanup(&p);
    }
    CHECK(found, "F0179 animated-armour attack flip requests its sound");
}

static void test_c38_attacking_aspect_continues_without_damage(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    const struct DM1_Event_V1 *aspect_event;
    uint8_t raw[160];
    uint32_t first_tick;
    int aspect_event_index;

    printf("\n-- CSB C38 active attack animation continuation --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 17u; /* C17 Giant Wasp: GraphicInfo 0xF23D. */
    raw[87] = 0u;
    test_put_le16(raw, 88, 8u);
    test_put_le16(raw, 96, (uint16_t)((2u << 8) | 6u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.party_state.Champions[0].MaximumHealth = 500;
    profile.party_state.Champions[0].Cell = 3;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(23u);
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].cells = 0u;
    profile.active_group_state[0].directions = 2u;
    profile.active_group_state[0].aspect[0] = 0x80u;

    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    profile.csbwin_last_monster_attack_time = UINT32_MAX;
    first_tick = profile.game_time;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "active-attack C38 dispatches at the current timeline boundary");
    CHECK(profile.csbwin_last_monster_attack_time == UINT32_MAX,
          "attack animation continuation does not call F0207");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500 &&
              (profile.active_group_state[0].aspect[0] & 0x80u) == 0u,
          "F0179(false) clears active attack immediately without another hit");
    CHECK(profile.active_group_state[0].aspect[0] == 0x46u,
          "F0179(false) applies the source offset and non-attack flip state");
    CHECK(count_queued_event_type(
              &profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0) == 1 &&
              count_queued_event_type(
                  &profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 0,
          "active C38 schedules its C33 aspect continuation before another attack");
    aspect_event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
    aspect_event = aspect_event_index >= 0
        ? &profile.timeline_queue.events[aspect_event_index] : NULL;
    CHECK(aspect_event &&
              DM1_MAP_TIME_TIME(aspect_event->map_time) == first_tick + 1u &&
              aspect_event->c_effect == 19u,
          "C17 uses ReDMCSB aspect delay 1 and preserves 19 attack ticks");
    CHECK(profile.csbwin_random_seed == 0xB2D0F73Fu,
          "C38 continuation consumes the source F0179 and F0209 RNG sequence");
}

static void make_c38_wasp_projectile_fixture(
    CSB_V1_RuntimeProfile *profile,
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    int creature_count,
    uint16_t first_health,
    uint16_t second_health)
{
    make_real_format_square_event_dungeon(dungeon, raw, 160u);
    dungeon->square_first_thing_base = 66;
    dungeon->square_first_thing_count = 1;
    dungeon->thing_data_bases[4] = 82;
    dungeon->thing_type_counts[4] = 1;
    dungeon->thing_data_bases[14] = 108;
    dungeon->thing_type_counts[14] = 2;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 17u;
    raw[87] = 0u;
    test_put_le16(raw, 88, first_health);
    test_put_le16(raw, 90, second_health);
    test_put_le16(raw, 96, (uint16_t)(0x0206u |
        (uint16_t)((creature_count - 1) << 5)));

    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_handle = dungeon;
    profile->current_level = 0;
    profile->party_x = 1;
    profile->party_y = 2;
    profile->champion_count = 1;
    profile->party_state_valid = 1;
    profile->party_state.ChampionCount = 1;
    profile->party_state.LeaderIndex = 0;
    profile->party_state.Champions[0].CurrentHealth = 500;
    profile->party_state.Champions[0].MaximumHealth = 500;
    profile->party_state.Champions[0].Cell = 3;
    profile->csbwin_random_seed_valid = 1;
    profile->csbwin_random_seed = test_c38_seed_before_f0228(11u);
    profile->active_group_state_count = 1;
    profile->active_group_state[0].valid = 1;
    profile->active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile->active_group_state[0].map_index = 0;
    profile->active_group_state[0].map_x = 1;
    profile->active_group_state[0].map_y = 1;
    profile->active_group_state[0].cells = 0u;
    profile->active_group_state[0].directions = 2u;
}

static void make_test_c14_record(
    uint8_t *raw,
    int base,
    int slot,
    uint16_t next_thing)
{
    const int offset = base + slot * 8;
    test_put_le16(raw, offset, next_thing);
    test_put_le16(raw, offset + 2, THING_NONE);
    raw[offset + 4] = 255u;
    raw[offset + 5] = 255u;
    test_put_le16(raw, offset + 6, 0u);
}

static void queue_c14_move_for_slot(
    CSB_V1_RuntimeProfile *profile,
    uint8_t *raw,
    int attack)
{
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first_move;
    int created_slot = -1;

    memset(&input, 0, sizeof(input));
    memset(&first_move, 0, sizeof(first_move));
    input.category = PROJECTILE_CATEGORY_KINETIC;
    input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.ownerIndex = 0;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = 0;
    input.direction = 2;
    input.firstMoveGraceFlag = 1;
    input.kineticEnergy = attack;
    input.attack = attack;
    input.launcherStrength = 100;
    input.stepEnergy = 8;
    input.currentTick = (int)profile->game_time;
    input.associatedThing = THING_NONE;
    if (F0810_PROJECTILE_Create_Compat(
            &input, &profile->projectiles, &created_slot, &first_move) == 1) {
        queue_projectile_move_event(profile, &first_move);
        make_test_c14_record(
            raw, 108, created_slot,
            test_get_le16(raw, 66));
        test_put_le16(raw, 66, (uint16_t)((14u << 10) | created_slot));
    } else {
        CHECK(0, "C14 fixture creates a pending projectile");
    }
}

static void queue_c14_fireball_for_black_flame(
    CSB_V1_RuntimeProfile *profile,
    uint8_t *raw)
{
    struct ProjectileCreateInput_Compat input;
    struct TimelineEvent_Compat first_move;
    int created_slot = -1;

    memset(&input, 0, sizeof(input));
    memset(&first_move, 0, sizeof(first_move));
    input.category = PROJECTILE_CATEGORY_MAGICAL;
    input.subtype = PROJECTILE_SUBTYPE_FIREBALL;
    input.ownerKind = PROJECTILE_OWNER_CHAMPION;
    input.ownerIndex = 0;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 0;
    input.cell = 0;
    input.direction = 2;
    input.firstMoveGraceFlag = 0;
    input.kineticEnergy = 80;
    input.attack = 40;
    input.launcherStrength = 40;
    input.stepEnergy = 8;
    input.currentTick = (int)profile->game_time;
    input.associatedThing = (int16_t)0xFF80u;
    if (F0810_PROJECTILE_Create_Compat(
            &input, &profile->projectiles, &created_slot, &first_move) == 1) {
        queue_projectile_move_event(profile, &first_move);
        make_test_c14_record(raw, 108, created_slot,
                             test_get_le16(raw, 66));
        test_put_le16(raw, 66, (uint16_t)((14u << 10) | created_slot));
    } else {
        CHECK(0, "Black Flame fixture creates a Fireball C14");
    }
}

/* F0209 checks the aspect before rejecting an obsolete ordinal. */
/* F0209:2404 passes packed Cells to F0218, which compares it
 * directly to the projectile's single cell (the source BUG0_70). */
/* F0209's final F0202 probe can hit the party while walking
 * toward an older target, even though F0200 cannot see the party. */
static void test_c38_last_probe_blocked_by_party(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 party-blocked final probe --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.party_x = 1;
    profile.party_y = 0;
    profile.active_group_state[0].directions = 2u; /* South, away from party. */
    profile.active_group_state[0].target_map_x = 2;
    profile.active_group_state[0].target_map_y = 1;
    raw[real_format_square_offset(2, 1)] = 0;
    raw[real_format_square_offset(1, 2)] = 0;
    raw[real_format_square_offset(0, 1)] = 0;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(1u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              (test_get_le16(raw, 96) & 0x000fu) == 6u &&
              find_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) >= 0,
          "C38 last movement probe blocked by the party enters C6");
}

static void test_c38_walk_to_reached_target(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 reached last target --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.active_group_state[0].directions = 0u;
    profile.active_group_state[0].target_map_x = 1;
    profile.active_group_state[0].target_map_y = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(8u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    {
        uint32_t expected_seed = 8u; /* Immediately after F0228. */
        int draw;
        for (draw = 0; draw < 9; ++draw)
            (void)test_source_random(&expected_seed, 65536);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  (test_get_le16(raw, 96) & 0x000fu) == 0u &&
                  (profile.active_group_state[0].directions & 3u) == 3u &&
                  profile.csbwin_random_seed == expected_seed,
              "C38 reaching the last target chooses facing without repeating F0228 or F0200");
    }
}

static void test_c38_lost_sight_stops_group_attack(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 lost sight --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 2, 200u, 100u);
    profile.active_group_state[0].directions = 0u; /* North, party south. */
    profile.active_group_state[0].aspect[1] = 0x80u;
    queue_future_creature_event(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1, 1, profile.game_time + 5u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              find_queued_event_type(
                  &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) < 0 &&
              (profile.active_group_state[0].aspect[1] & 0x80u) == 0u,
          "C38 losing whole-group sight calls F0182 before approaching");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 2, 200u, 100u);
    raw[86] = CSB_CREATURE_TYPE_RED_DRAGON;
    profile.active_group_state[0].directions = 0x0au; /* Both south. */
    profile.active_group_state[0].aspect[1] = 0x80u;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(8u);
    queue_future_creature_event(
        &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1, 1, profile.game_time + 5u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              find_queued_event_type(
                  &profile, DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) < 0 &&
              (profile.active_group_state[0].aspect[1] & 0x80u) == 0u,
          "C38 failed ranged attack stops the whole group before approaching");
}

static void test_c38_melee_shared_random_stream(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    uint32_t seed;
    make_c38_giggler_steal_fixture(&profile, &dungeon, raw, sizeof(raw), 400001u);
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    raw[86] = 13u; /* Couatl */
    profile.csbwin_random_seed = test_c38_seed_before_f0228(12u);
    seed = profile.csbwin_random_seed;
    (void)csb_v1_runtime_tick_v1(&profile);
    /* F0209/F0207 select the target, F0230 consumes the shared G0349
     * stream, and F0179/F0208 schedule the next attack from that stream. */
    for (int draw = 0; draw < 27; ++draw)
        (void)test_source_random(&seed, 65536);
    CHECK(profile.csbwin_random_seed == seed,
          "F0230 melee and F0179 scheduling share the G0349 stream");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 440,
          "F0230 uses the shared stream for the melee hit");
}

static void test_c38_centered_prefer_back_row_rng(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 back-row RNG --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    raw[86] = 6u; /* Screamer: PREFER_BACK_ROW, quarter-square, no ATTACK_ANY. */
    profile.active_group_state[0].cells = 0xffu;
    raw[87] = 0xffu;
    profile.party_state.Champions[0].Cell = 0u;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(25u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "centered Screamer dispatches");
    {
        uint32_t expected_seed = 25u; /* state immediately after F0228 */
        int draw;
        /* F0209 shuffle, range, PREFER_BACK_ROW, F0207 target,
         * F0286/F0228 target direction, F0230 combat, F0179 and F0209 timers. */
        for (draw = 0; draw < 9; ++draw)
            (void)test_source_random(&expected_seed, 65536);
        CHECK(profile.csbwin_random_seed == expected_seed,
              "F0209 consumes back-row M004 before the centered-cell test");
    }
}

static void test_c38_packed_group_impact_cell(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 packed group impact cell --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 2, 8u, 100u);
    profile.active_group_state[0].cells = 4u; /* cells 0 and 1 */
    raw[87] = 4u;
    queue_c14_move_for_slot(&profile, raw, 255);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.projectiles.count == 1 &&
              ((test_get_le16(raw, 96) >> 5) & 3u) == 1u &&
              test_get_le16(raw, 88) == 8u,
          "C38 packed Cells above 3 cannot match an F0218 projectile cell");
}

static void test_c38_stale_creature_ordinal(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 stale creature ordinal --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.csbwin_random_seed = test_c38_seed_before_f0228(8u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.csbwin_random_seed == 8u &&
              profile.timeline_queue.eventCount == 0,
          "stale non-attacking C39 consumes F0228 before being discarded");

    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.active_group_state[0].aspect[1] = 0x80u;
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              (profile.active_group_state[0].aspect[1] & 0x80u) == 0u &&
              find_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_1) >= 0,
          "stale attacking C39 completes F0179 before the ordinal rejection");
}

/* F0209:2365-2373 uses the low bits of GroupCellsCriteria
 * directly when a centered quarter-square creature is not adjacent. */
static void test_c38_centered_cell_shuffle(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];

    printf("\n-- CSB C38 centered cell shuffle --\n");
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.party_x = 2;
    profile.party_y = 2;
    profile.active_group_state[0].cells = 0xffu;
    raw[87] = 0xffu;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(79u);
    queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0, 0, 1, 1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "centered C38 dispatches");
    CHECK(profile.active_group_state[0].cells == 3u && raw[87] == 3u,
          "F0209 normalizes centered cell from source criteria");
}

/* F0209 T0209135 updates F0179 for the whole group after a cell
 * move, then adds the dispatched C.Ticks to the aspect deadline. */
static void test_c38_cell_move_carries_aspect_deadline(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    uint32_t aspect_deadline[2] = {0, 0};
    uint32_t behavior_deadline[2] = {0, 0};
    uint32_t seeds[2] = {0, 0};
    int i;

    printf("\n-- CSB C38 cell-move aspect deadline --\n");
    for (i = 0; i < 2; ++i) {
        int a, b;
        const struct DM1_Event_V1 *event;
        make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
        queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
                           i ? 7 : 0, 1, 1);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C38 cell movement dispatches");
        CHECK(profile.active_group_state[0].cells == 3u && raw[87] == 3u,
              "C38 moves the quarter-square creature before attacking");
        a = find_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0);
        b = find_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0);
        CHECK((a >= 0) != (b >= 0), "C38 queues one aspect/behavior boundary");
        if (a < 0 && b < 0) continue;
        event = &profile.timeline_queue.events[a >= 0 ? a : b];
        aspect_deadline[i] = DM1_MAP_TIME_TIME(event->map_time) +
            (a >= 0 ? 0u : event->c_effect);
        behavior_deadline[i] = DM1_MAP_TIME_TIME(event->map_time) +
            (a >= 0 ? event->c_effect : 0u);
        seeds[i] = profile.csbwin_random_seed;
    }
    CHECK(aspect_deadline[1] == aspect_deadline[0] + 7u &&
              behavior_deadline[1] == behavior_deadline[0],
          "C38 carries C.Ticks only into the aspect deadline after moving");
    CHECK(seeds[0] == seeds[1], "C.Ticks does not change source RNG draws");
}

static void test_c38_quarter_square_repositions_before_melee(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int i;

    printf("\n-- CSB C38 quarter-square cell reposition --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 17u; /* C17 Giant Wasp: quarter-square, melee range 1. */
    raw[87] = 0u;  /* Cell 0 cannot attack the party to the south. */
    test_put_le16(raw, 88, 8u);
    test_put_le16(raw, 96, (uint16_t)((2u << 8) | 6u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.party_state.Champions[0].MaximumHealth = 500;
    profile.party_state.Champions[0].Cell = 3;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(11u);
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].cells = 0u;
    profile.active_group_state[0].directions = 2u;

    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "quarter-square C38 dispatches at the current timeline boundary");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500 &&
              profile.active_group_state[0].cells == 3u &&
              raw[87] == 3u &&
              (profile.active_group_state[0].aspect[0] & 0x80u) == 0u,
          "C38 moves the wasp to an attackable cell without dealing damage");
    CHECK(profile.timeline_queue.eventCount == 1 &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[0].map_time) ==
                  profile.game_time,
          "quarter-square C38 retries after half MovementTicks, clamped to one");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              (profile.active_group_state[0].aspect[0] & 0x80u) != 0u,
          "quarter-square creature can attack after moving into a legal cell");

    /* ReDMCSB F0209 shuffles a lone non-full creature before checking
     * whether it faces the party. The C38 event must therefore update the
     * visible cell even when this invocation only turns the creature. */
    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.active_group_state[0].directions = 0u;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(8u);
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "misfacing wasp consumes a C38 turn without an attack");
    CHECK(profile.active_group_state[0].cells == 0xFFu && raw[87] == 0xFFu,
          "C38 applies the pre-facing one-in-four center-cell shuffle");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 500 &&
              profile.timeline_queue.eventCount == 1 &&
              queued_group_behavior_deadline(
                  &profile.timeline_queue.events[0]) == 2u,
          "pre-facing shuffle does not damage the party and schedules a turn retry");

    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.active_group_state[0].directions = 0u;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(79u); /* M006 yields 0x0707 after F0228. */
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.active_group_state[0].cells == 1u && raw[87] == 1u,
          "quarter-cell shuffle moves relative to its old cell, not RNG low bits");

    make_c38_wasp_projectile_fixture(&profile, &dungeon, raw, 1, 200u, 0u);
    profile.active_group_state[0].cells = 0xFFu;
    raw[87] = 0xFFu;
    profile.csbwin_random_seed = test_c38_seed_before_f0228(79u);
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              profile.active_group_state[0].cells == 0xFFu &&
              raw[87] == 0xFFu,
          "centered quarter-square creature stays centered during low shuffle criteria");

    /* F0209 calls F0218 with the old ActiveGroup.Cells before committing a
     * C38 quarter-cell shuffle. Two C14 impacts must use square-list order
     * and remove the group before C04 byte 5 is rewritten. */
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 2, 8u, 8u);
    queue_c14_move_for_slot(&profile, raw, 255);
    queue_c14_move_for_slot(&profile, raw, 255);
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 F0218 fixture dispatches the quarter-square attack");
    CHECK(profile.projectiles.count == 0 &&
              count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 0 &&
              count_queued_event_type(
                  &profile, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS) == 0,
          "F0218 continues through C14s after partial group compaction");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1) ==
              THING_ENDOFLIST,
          "lethal F0218 projectile impact removes the group before C38 cell writeback");
    CHECK(raw[87] == 0u,
          "lethal F0218 impact leaves the pre-shuffle C04 cell unchanged");

    /* Slot 0 is weaker and created first, while slot 1 is stronger and
     * prepended later. ReDMCSB follows the intrusive list (slot 1, then 0):
     * the first impact kills creature 0, then the weak impact damages the
     * compacted survivor and allows C38 to finish its cell shuffle. */
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 2, 50u, 100u);
    queue_c14_move_for_slot(&profile, raw, 28);
    queue_c14_move_for_slot(&profile, raw, 255);
    CHECK((test_get_le16(raw, 66) & 0x03ffu) == 1u,
          "C14 square chain order differs from allocated slot order");
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 dispatches with reused-slot C14 list ordering");
    CHECK(profile.projectiles.count == 0 && raw[87] == 3u &&
              profile.active_group_state[0].cells == 3u,
          "C38 observes the final nonlethal outcome in square-list order");
    CHECK(test_get_le16(raw, 88) < 100u,
          "the second C14 damages the surviving creature after compaction");

    /* A nonlethal F0217 hit creates the source C30 reaction before C38
     * publishes its new cell and schedules its movement retry. */
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 1, 200u, 0u);
    queue_c14_move_for_slot(&profile, raw, 255);
    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        1,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C38 C30 fixture dispatches the quarter-square attack");
    CHECK(profile.projectiles.count == 0 && raw[87] == 3u &&
              profile.active_group_state[0].cells == 3u,
          "nonlethal F0218 hit preserves damage while committing the new cell");
    CHECK(count_queued_event_type(
              &profile, DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE) == 1,
          "surviving projectile target receives the source-timed C30 reaction");
    {
        int reaction_index = find_queued_event_type(
            &profile, DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE);
        const struct DM1_Event_V1 *reaction = reaction_index >= 0
            ? &profile.timeline_queue.events[reaction_index] : NULL;
        CHECK(reaction &&
                  DM1_MAP_TIME_TIME(reaction->map_time) == 1u &&
                  reaction->priority == 254u,
              "C17 C30 uses source one-tick delay and movement priority");
    }

    /* ReDMCSB F0217 heals Black Flame with Fireball and bypasses F0190/C30.
     * The CSB bridge must preserve that special outcome while consuming C14. */
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 1, 990u, 0u);
    raw[86] = 11u;
    raw[87] = 0xFFu;
    profile.active_group_state[0].cells = 0xFFu;
    dungeon.square_first_thing_count = 2;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0u);
    test_put_le16(raw, 66, THING_ENDOFLIST);
    test_put_le16(raw, 68, (uint16_t)(4u << 10));
    queue_c14_fireball_for_black_flame(&profile, raw);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "Black Flame Fireball advances to the group square");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "Black Flame Fireball C48 impact dispatches");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "Black Flame Fireball crosses into the target cell");
    CHECK(test_get_le16(raw, 88) == 1000u,
          "F0217 Fireball impact heals Black Flame to its 1000 HP cap");
    CHECK(profile.projectiles.count == 0 && profile.explosions.count == 0 &&
              count_queued_event_type(
                  &profile, DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE) == 0,
          "Black Flame healing consumes C14 without explosion or C30 reaction");

    /* F0219 enters a new square and calls F0217. F0190 rejects Defense
     * 255, but F0217 still queues C30 for the surviving group. */
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 1, 200u, 0u);
    raw[86] = CSB_CREATURE_TYPE_LORD_CHAOS;
    raw[87] = 0xFFu;
    profile.active_group_state[0].cells = 0xFFu;
    dungeon.square_first_thing_count = 2;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 62, 0u);
    test_put_le16(raw, 66, THING_ENDOFLIST);
    test_put_le16(raw, 68, (uint16_t)(4u << 10));
    queue_c14_fireball_for_black_flame(&profile, raw);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "immune group projectile advances");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "immune group projectile impact dispatches");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "immune group projectile crosses into target");
    CHECK(test_get_le16(raw, 88) == 200u,
          "F0190 leaves Defense 255 creature health unchanged");
    CHECK(profile.projectiles.count == 0 && count_queued_event_type(
              &profile, DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE) == 1,
          "F0217 consumes C14 and queues C30 for the immune survivor");
}

static void test_csb_f0213_giggler_death_has_no_fixed_drop_sound(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    uint32_t sound_requests_before;

    printf("\n-- CSB F0213 Giggler death without fixed-drop sound --\n");
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 1, 1u, 0u);
    /* Put the projectile's source square and the C02 target square in
     * separate real-format Thing lists, as in the Black Flame C49 fixture. */
    raw[86] = CSB_CREATURE_TYPE_GIGGLER;
    raw[87] = 0xffu;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    /* Real-format square heads are indexed x * height + y. */
    test_put_le16(raw, 66 + (1 * 5 + 0) * 2, THING_ENDOFLIST);
    test_put_le16(raw, 66 + (1 * 5 + 1) * 2, (uint16_t)(4u << 10));
    CHECK((CREATURE_GetProfile_Compat(CSB_CREATURE_TYPE_GIGGLER)->attributes &
           CREATURE_ATTR_MASK_DROP_FIXED) == 0,
          "C02 Giggler has no source fixed-possession attribute");

    queue_c14_fireball_for_black_flame(&profile, raw);
    sound_requests_before = profile.audio_runtime.totalRequests;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C02 F0213 fixture dispatches the first fireball movement");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C02 F0213 fixture dispatches the second fireball movement");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C02 fireball C49 reaches the group square");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C02 fireball C49 impact creates and resolves its F0213 burst");
    CHECK(profile.explosions.count > 0 &&
              profile.explosions.entries[0].sourceC25Priority ==
                  EXPLOSION_CSB_INITIAL_BURST_APPLIED_PC34,
          "C02 fireball impact records the immediate F0213/C25 receipt");
    CHECK(test_get_le16(raw, 82) == 0xffffu,
          "lethal F0213 removes the single C02 group from its Thing slot");
    CHECK(profile.audio_runtime.totalRequests == sound_requests_before + 1u &&
              profile.audio_runtime.pendingSoundIndex == CSB_V1_SOUND_NONE &&
              profile.audio_runtime.lastPlayedSoundIndex ==
                  CSB_V1_ATARI_ST_SOUND_WEAK_EXPLOSION,
          "F0213 emits its explosion sound without an inapplicable fixed-drop thud");
}

/* Give controlled C25 damage/drop fixtures an explicit shared source seed. */
static void seed_csb_c25_damage_fixture(
    CSB_V1_RuntimeProfile *profile,
    const struct ExplosionCreateInput_Compat *input,
    const struct TimelineEvent_Compat *first)
{
    profile->csbwin_random_seed = profile->dungeon_seed ^
        (uint32_t)first->fireAtTick ^
        ((uint32_t)input->mapX << 8) ^ ((uint32_t)input->mapY << 16);
}

static void test_csb_f0213_c19_nonmaterial_live_damage(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct DM1CreatureInfo_Compat creature_info;
    struct ProjectileInstance_Compat *projectile;
    uint8_t raw[160];
    uint16_t health_after_burst;

    printf("\n-- CSB C19 nonmaterial F0213 C49/C15 integration --\n");
    make_c38_wasp_projectile_fixture(
        &profile, &dungeon, raw, 1, 1000u, 0u);
    raw[86] = CREATURE_TYPE_MATERIALIZER;
    raw[87] = 0xffu;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    /* Keep a separate source C14 list before the C19 group list. C19 is
     * nonmaterial, so it admits the fireball; the closed door on that same
     * square creates C15 there for F0213 to find the group. */
    dungeon.square_first_thing_count = 2;
    test_put_le16(raw, 66, THING_ENDOFLIST);
    test_put_le16(raw, 68, (uint16_t)(4u << 10));
    raw[real_format_square_offset(1, 0)] |= 0x10u;
    raw[real_format_square_offset(1, 1)] =
        (uint8_t)((4u << 5) | 4u | 0x10u);
    CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(
              CREATURE_TYPE_MATERIALIZER, &creature_info) == 1 &&
              (creature_info.attributes & CREATURE_ATTR_MASK_NON_MATERIAL) != 0 &&
              creature_info.properties == 0xAC97 &&
              creature_info.resistances == 0x0F56 &&
              ((creature_info.resistances >> 4) & 0x0f) == 5,
          "C19 G0243 metadata selects M060 fire resistance 5 from Resistances[7:4]");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1) ==
              (4u << 10),
          "C19 group is linked to the door square's second real-format Thing list");

    queue_c14_fireball_for_black_flame(&profile, raw);
    projectile = &profile.projectiles.entries[0];
    CHECK(projectile->slotIndex == 0 &&
              projectile->projectileSubtype == PROJECTILE_SUBTYPE_FIREBALL,
          "C19 integration fixture creates one C14 fireball source");
    projectile->kineticEnergy = 255;
    raw[108 + projectile->slotIndex * 8 + 4] = 255u;

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C19 F0213 fixture dispatches the first fireball movement");
    /* F0219 advances between the two cells of the launch square,
     * then enters the nonmaterial group's square. F0217 rejects
     * the group impact, so the door is tested on the following
     * within-square step. F0213 then bursts on that square. */
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.projectiles.entries[0].mapX == 1 &&
          profile.projectiles.entries[0].mapY == 0 &&
          profile.explosions.count == 0,
          "C19 fireball advances across the launch square");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.projectiles.entries[0].mapX == 1 &&
          profile.projectiles.entries[0].mapY == 1 &&
          profile.explosions.count == 0 && test_get_le16(raw, 88) == 1000u,
          "C19 nonmaterial group admits the fireball onto the door square");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C19 fireball hits the door on its next within-square step");
    CHECK(profile.explosions.count > 0 &&
              profile.explosions.entries[0].sourceC25Priority ==
                  EXPLOSION_CSB_INITIAL_BURST_APPLIED_PC34,
          "C19 C15 records its immediate-burst receipt for the following C25");
    CHECK(test_get_le16(raw, 88) < 1000u,
          "C19 live C49/C15 path applies F0213 damage using M060 resistance metadata");
    health_after_burst = test_get_le16(raw, 88);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              test_get_le16(raw, 88) == health_after_burst,
          "C19's following C25 does not apply the initial F0213 damage twice");
}

static void test_c38_invisibility_media_sight(void)
{
    static const struct { int variant, sees; } cases[] = {
        { CSB_V1_VARIANT_ST21_EN, 0 },
        { CSB_V1_VARIANT_ST_F20E, 0 },
        { CSB_V1_VARIANT_AMIGA31_EN, 1 },
        { CSB_V1_VARIANT_AMIGA35_EN, 1 },
        { CSB_V1_VARIANT_FMTOWNS_EN, 1 },
        { CSB_V1_VARIANT_FMTOWNS_JA, 1 }
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData d;
        uint8_t raw[160];
        make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 0);
        raw[86] = 5u; /* Ruster, no SEE_INVISIBLE. */
        p.variant_id = (CSB_V1_VariantId)cases[i].variant;
        p.csbwin_character_tail_invisible = 1u;
        p.csbwin_random_seed = 66u;
        p.csbwin_random_seed_valid = 1;
        p.csbwin_last_monster_attack_time = UINT32_MAX;
        /* F0228 consumes one draw. MEDIA720 F0200 starts at -10
         * but adjacent awareness can still succeed for this seed.
         * MEDIA020 returns before any sight rolls. */
        CHECK(csb_v1_runtime_tick_v1(&p) == 1,
              "invisible-party C38 dispatches");
        CHECK((p.csbwin_last_monster_attack_time != UINT32_MAX) == cases[i].sees,
              "C38 invisible adjacent sight follows the source media policy");
    }
}

static void test_c38_rechecks_group_sight_before_turning(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[160];

    make_c38_giggler_steal_fixture(&p, &d, raw, sizeof(raw), 0);
    raw[86] = 5u; /* Ruster, sight 2, no night vision or side attack. */
    test_put_le16(raw, 96, (uint16_t)((1u << 8) | 6u));
    p.party_x = 2;
    p.party_y = 2;
    p.dungeon_view_palette_index = 8;
    p.csbwin_random_seed = test_c38_seed_before_f0228(259u);
    /* GROUP.C F0228 selects south from the southeast diagonal. The
     * individual east-facing Ruster sees the party on the first F0200
     * jitter (7). F0209 then calls F0200 for the whole group before
     * turning, and its second jitter (0) fails. */
    CHECK(csb_v1_runtime_tick_v1(&p) == 1,
          "C38 dispatches the dim diagonal sight fixture");
    CHECK(p.party_state.Champions[0].CurrentHealth == 500 &&
              (test_get_le16(raw, 96) & 15u) == 7u,
          "C38 enters C7 when the source whole-group sight recheck fails");
}

static void test_c38_closed_door_visibility_uses_map_door_set(void)
{
    int door_type;
    for (door_type = 0; door_type < 4; ++door_type) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[256];
        int i;
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 5;
        dungeon.level_heights[0] = 5;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        for (i = 0; i < 25; ++i) raw[i] = (uint8_t)(1u << 5);
        dungeon.square_first_thing_base = 40;
        dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[4] = 100;
        dungeon.thing_type_counts[4] = 1;
        dungeon.thing_data_bases[0] = 130;
        dungeon.thing_type_counts[0] = 1;
        dungeon.map_door_set0[0] = 1; /* Wooden */
        dungeon.map_door_set1[0] = door_type;
        raw[2 * 5 + 2] |= 0x10u;
        raw[2 * 5 + 3] = (uint8_t)((4u << 5) | 0x10u | 4u);
        test_put_le16(raw, 40, (uint16_t)(4u << 10));
        test_put_le16(raw, 42, 0u);
        test_put_le16(raw, 100, THING_ENDOFLIST);
        test_put_le16(raw, 102, THING_ENDOFLIST);
        raw[104] = 17u;
        raw[105] = 0u;
        test_put_le16(raw, 106, 200u);
        test_put_le16(raw, 114, (uint16_t)((2u << 8) | 6u));
        test_put_le16(raw, 130, THING_ENDOFLIST);
        test_put_le16(raw, 132, 1u); /* Select DoorSet1. */
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 2;
        profile.party_y = 4;
        profile.champion_count = 1;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderIndex = 0;
        profile.party_state.Champions[0].CurrentHealth = 500;
        profile.party_state.Champions[0].MaximumHealth = 500;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 1u;
        profile.active_group_state_count = 1;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 2;
        profile.active_group_state[0].map_y = 2;
        profile.active_group_state[0].directions = 2u;
        profile.active_group_state[0].target_map_x = 0;
        profile.active_group_state[0].target_map_y = 0;
        queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
                           DM1_EFFECT_SET, 2, 2);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C38 closed-door sight fixture dispatches");
        CHECK((profile.active_group_state[0].target_map_x == 2 &&
               profile.active_group_state[0].target_map_y == 4) ==
                  (door_type == 0 || door_type == 3),
              "F0197 sight uses the selected map door material");
    }
}

static void test_f20_f31_wander_smells_unseen_party(void)
{
    const CSB_V1_VariantId variants[4] = {
        CSB_V1_VARIANT_FMTOWNS_EN, CSB_V1_VARIANT_FMTOWNS_JA,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J
    };
    int variant;
    for (variant = 0; variant < 4; ++variant) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[256];
        int i;
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 5;
        dungeon.level_heights[0] = 5;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        for (i = 0; i < 25; ++i) raw[i] = (uint8_t)(1u << 5);
        dungeon.square_first_thing_base = 40;
        dungeon.square_first_thing_count = 2;
        dungeon.thing_data_bases[4] = 100;
        dungeon.thing_type_counts[4] = 1;
        dungeon.thing_data_bases[5] = 140;
        dungeon.thing_type_counts[5] = 1;
        raw[2 * 5 + 2] |= 0x10u;
        raw[2 * 5 + 3] |= 0x10u;
        test_put_le16(raw, 40, (uint16_t)(4u << 10));
        test_put_le16(raw, 42, (uint16_t)(5u << 10));
        test_put_le16(raw, 140, THING_ENDOFLIST);
        test_put_le16(raw, 100, THING_ENDOFLIST);
        test_put_le16(raw, 102, THING_ENDOFLIST);
        raw[104] = 17u; /* Smell range 4; party is two squares away. */
        raw[105] = 0u;
        test_put_le16(raw, 106, 200u);
        test_put_le16(raw, 114, 0u); /* C0, facing north. */
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = variants[variant];
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 2;
        profile.party_y = 4;
        profile.champion_count = 1;
        profile.game_time = 100;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 1u;
        profile.active_group_state_count = 1;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 2;
        profile.active_group_state[0].map_y = 2;
        profile.active_group_state[0].directions = 0u;
        queue_square_event(&profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
                           DM1_EFFECT_SET, 2, 2);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "F20/F31 smell fixture dispatches");
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 3) ==
                  (int)(4u << 10),
              "F20/F31 C0 follows a nearby unseen party without a scent trail");
    }
}

static void test_c38_hidden_party_returns_to_group_approach(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    int i;

    printf("\n-- CSB C38 hidden-party approach fallback --\n");
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 5;
    dungeon.level_heights[0] = 5;
    dungeon.level_offsets[0] = 0;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    for (i = 0; i < 25; ++i) {
        raw[i] = (uint8_t)(1u << 5); /* Corridor. */
    }
    dungeon.square_first_thing_base = 40;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 100;
    dungeon.thing_type_counts[4] = 1;
    for (i = 0; i < 5; ++i) test_put_le16(raw, 60 + i * 2, 0u);
    /* A wall separates the wasp at (2,2) from the last-seen party at (2,4). */
    raw[2 * 5 + 3] = 0u;
    raw[2 * 5 + 2] |= 0x10u;
    test_put_le16(raw, 40, (uint16_t)(4u << 10));
    test_put_le16(raw, 100, THING_ENDOFLIST);
    test_put_le16(raw, 102, THING_ENDOFLIST);
    raw[104] = 17u; /* C17 Giant Wasp. */
    raw[105] = 0u;
    test_put_le16(raw, 106, 200u);
    test_put_le16(raw, 114, (uint16_t)((2u << 8) | 6u));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 2;
    profile.party_y = 4;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.party_state.Champions[0].CurrentHealth = 500;
    profile.party_state.Champions[0].MaximumHealth = 500;
    profile.party_state.Champions[0].Cell = 3;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 1u;
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 2;
    profile.active_group_state[0].map_y = 2;
    profile.active_group_state[0].cells = 0u;
    profile.active_group_state[0].directions = 2u;
    profile.active_group_state[0].target_map_x = 2;
    profile.active_group_state[0].target_map_y = 4;

    queue_square_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        DM1_EFFECT_SET,
        2,
        2);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "blocked C38 event dispatches without an attack");
    CHECK((test_get_le16(raw, 114) & 0x000Fu) == 7u &&
              profile.party_state.Champions[0].CurrentHealth == 500,
          "invisible party sends C6 back to C7 without champion damage");
    CHECK(profile.active_group_state[0].target_map_x == 2 &&
              profile.active_group_state[0].target_map_y == 4,
          "C7 keeps the last-seen target while the wall blocks sight");
}

static void test_c37_group_approach_teleporter_rotation(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[180];
    struct DM1_Event_V1 ev;
    int event_index;
    uint16_t flags;

    printf("\n-- CSB C37 group chained teleporter movement --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[1] = 82;
    dungeon.thing_type_counts[1] = 2;
    dungeon.thing_data_bases[4] = 100;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[real_format_square_offset(0, 1)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[real_format_square_offset(1, 1)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[real_format_square_offset(2, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 2);
    test_put_le16(raw, 60 + 2 * 2, 3);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 68, (uint16_t)(1u << 10));
    test_put_le16(raw, 70, (uint16_t)((1u << 10) | 1u));
    test_put_le16(raw, 72, 0xfffeu);
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84,
                  (uint16_t)(1u | (1u << 5) | (1u << 10) |
                             (1u << 13) | 0x8000u));
    test_put_le16(raw, 86, 0u);
    test_put_le16(raw, 88, 0xfffeu);
    test_put_le16(raw, 90,
                  (uint16_t)(2u | (1u << 5) | (1u << 10) |
                             (1u << 13) | 0x8000u));
    test_put_le16(raw, 92, 0u);
    test_put_le16(raw, 100, 0xfffeu);
    test_put_le16(raw, 102, 0u);
    raw[104] = 9u;
    raw[105] = 0u;
    test_put_le16(raw, 106, 40u);
    test_put_le16(raw, 108, 0u);
    test_put_le16(raw, 110, 0u);
    test_put_le16(raw, 112, 0u);
    test_put_le16(raw, 114, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 0;
    profile.active_group_state[0].map_y = 0;
    profile.active_group_state[0].directions = 1u;
    profile.active_group_state[0].cells = 0u;
    profile.active_group_state[0].target_map_x = 0;
    profile.active_group_state[0].target_map_y = 1;
    profile.active_group_state[0].last_move_time = profile.game_time - 127u;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 group teleporter fixture queues the approach event");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 group chained teleporter fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 66) == 0xfffeu,
          "C37 group chained teleporter removes the group from the source square");
    CHECK(test_get_le16(raw, 68) == (uint16_t)(1u << 10),
          "C37 group chained teleporter leaves the first C05 thing in place");
    CHECK(test_get_le16(raw, 70) == (uint16_t)((1u << 10) | 1u),
          "C37 group chained teleporter leaves the second C05 thing in place");
    CHECK(test_get_le16(raw, 72) == (uint16_t)(4u << 10),
          "C37 group chained teleporter links the group at the final target");
    CHECK(test_get_le16(raw, 100) == 0xfffeu,
          "C37 group chained teleporter terminates the moved group chain");
    CHECK(profile.audio_runtime.totalRequests >= 2u,
          "F0267 requests audible creature teleporter buzzes on the party map");
    flags = test_get_le16(raw, 114);
    CHECK(raw[105] == 2u && ((flags >> 8) & 0x03u) == 3u,
          "C37 F0262 rotates active directions, ignoring stale raw direction");
    event_index = find_queued_group_boundary(&profile);
    CHECK(event_index >= 0 &&
              profile.timeline_queue.events[event_index].b_mapX == 2 &&
              profile.timeline_queue.events[event_index].b_mapY == 1,
          "C37 group chained teleporter requeues behavior from the final target");

    {
        uint32_t silent_requests = 0;
        for (int audible = 0; audible < 2; ++audible) {
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.level_count = 2;
        dungeon.level_widths[1] = 3;
        dungeon.level_heights[1] = 3;
        dungeon.level_offsets[1] = 9;
        dungeon.square_first_thing_base = 120;
        dungeon.square_first_thing_count = 3;
        dungeon.thing_data_bases[1] = 136;
        dungeon.thing_type_counts[1] = 1;
        dungeon.thing_data_bases[4] = 152;
        dungeon.thing_type_counts[4] = 1;
        raw[dungeon.level_offsets[0] + real_format_square_offset(0, 0)] =
            (uint8_t)((1u << 5) | 0x10u);
        raw[dungeon.level_offsets[0] + real_format_square_offset(0, 1)] =
            (uint8_t)((5u << 5) | 0x10u | 0x08u);
        raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] =
            (uint8_t)((1u << 5) | 0x10u);
        test_put_le16(raw, 44 + dungeon.level_count * 16 + 0 * 2, 0);
        test_put_le16(raw, 44 + dungeon.level_count * 16 + 4 * 2, 2);
        test_put_le16(raw, 120, (uint16_t)(4u << 10));
        test_put_le16(raw, 122, (uint16_t)(1u << 10));
        test_put_le16(raw, 124, 0xfffeu);
        test_put_le16(raw, 136, 0xfffeu);
        test_put_le16(raw, 138,
                      (uint16_t)(1u | (1u << 5) | (1u << 10) |
                                 (1u << 13) | (audible ? 0x8000u : 0u)));
        test_put_le16(raw, 140, (uint16_t)(1u << 8));
        test_put_le16(raw, 152, 0xfffeu);
        test_put_le16(raw, 154, 0u);
        raw[156] = 9u;
        raw[157] = 0u;
        test_put_le16(raw, 158, 40u);
        test_put_le16(raw, 160, 0u);
        test_put_le16(raw, 162, 0u);
        test_put_le16(raw, 164, 0u);
        test_put_le16(raw, 166, 0x0207u);

        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 0;
        profile.party_y = 2;
        profile.champion_count = 1;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.LeaderIndex = 0;
        profile.leader_index = 0;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.party_state.Champions[0].Attributes = 0;
        profile.party_state.Champions[0].Cell = 0;

        memset(&ev, 0, sizeof(ev));
        ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
        ev.priority = 234u;
        ev.b_mapX = 0;
        ev.b_mapY = 0;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
              "C37 cross-map group teleporter fixture queues the approach event");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C37 cross-map group teleporter fixture dispatches the approach event");
        CHECK(test_get_le16(raw, 120) == 0xfffeu,
              "C37 cross-map group teleporter removes the group from map 0 source");
        CHECK(test_get_le16(raw, 122) == (uint16_t)(1u << 10),
              "C37 cross-map group teleporter leaves the source C05 in place");
        CHECK(test_get_le16(raw, 124) == (uint16_t)(4u << 10),
              "C37 cross-map group teleporter links the group at map 1 target");
        CHECK(test_get_le16(raw, 152) == 0xfffeu,
              "C37 cross-map group teleporter terminates the moved group chain");
        flags = test_get_le16(raw, 166);
        CHECK(raw[157] == 1u && ((flags >> 8) & 0x03u) == 3u,
              "C37 cross-map group teleporter applies F0262 relative rotation");
        event_index = find_queued_event_type(&profile,
                                             DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        CHECK(event_index >= 0 &&
                  DM1_MAP_TIME_MAP(
                      profile.timeline_queue.events[event_index].map_time) == 1 &&
                  profile.timeline_queue.events[event_index].b_mapX == 1 &&
                  profile.timeline_queue.events[event_index].b_mapY == 1,
              "C37 cross-map group teleporter requeues behavior from map 1 target");

        if (!audible) silent_requests = profile.audio_runtime.totalRequests;
        else CHECK(profile.audio_runtime.totalRequests == silent_requests,
                   "F0267 does not request prioritized teleporter buzz on another map");
        }
    }

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 3;
    dungeon.level_widths[2] = 3;
    dungeon.level_heights[2] = 3;
    dungeon.level_offsets[2] = 18;
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.map_levels[2] = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[4] = 152;
    dungeon.thing_type_counts[4] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 1)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)((2u << 5) | 0x08u | 0x10u);
    raw[dungeon.level_offsets[2] + real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    {
        const uint16_t column_counts[9] = { 0, 2, 2, 2, 2, 3, 3, 3, 4 };
        for (int column = 0; column < 9; ++column)
            test_put_le16(raw, 44 + dungeon.level_count * 16 + column * 2,
                          column_counts[column]);
    }
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, (uint16_t)(1u << 10));
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 126, 0xfffeu);
    test_put_le16(raw, 136, 0xfffeu);
    test_put_le16(raw, 138,
                  (uint16_t)(1u | (1u << 5) | (1u << 10) |
                             (1u << 13)));
    test_put_le16(raw, 140, (uint16_t)(1u << 8));
    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 0u);
    raw[156] = 9u;
    raw[157] = 0u;
    test_put_le16(raw, 158, 40u);
    test_put_le16(raw, 160, 0u);
    test_put_le16(raw, 162, 0u);
    test_put_le16(raw, 164, 0u);
    test_put_le16(raw, 166, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x12345678u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 teleported pit fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 teleported pit fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 126) == (uint16_t)(4u << 10),
          "C37 teleported group falls to the next map");
    CHECK(test_get_le16(raw, 158) >= 18u && test_get_le16(raw, 158) <= 23u,
          "C37 teleported group receives F0191 fall damage");
    /* Shared LCG seed after eight draws from 0x12345678, including the
     * F0191 fall roll. The source stream must survive the transition. */
    CHECK(profile.csbwin_random_seed == UINT32_C(0xd9c14ec0),
          "C37 teleported group retains the F0191 random stream");

    for (int pit_case = 0; pit_case < 2; ++pit_case) {
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    /* ReDMCSB DUNGEON.C F0154 needs global map offsets/levels for the
     * pit fall to resolve a lower target map. */
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[4] = 152;
    dungeon.thing_type_counts[4] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 1)] =
        (uint8_t)((2u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[1] + real_format_square_offset(0, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 0 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 3 * 2, 2);
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 0u);
    raw[156] = pit_case ? 19u : 9u; /* Flying eye levitates; rat does not. */
    raw[157] = 0u;
    test_put_le16(raw, 158, 40u);
    test_put_le16(raw, 160, 0u);
    test_put_le16(raw, 162, 0u);
    test_put_le16(raw, 164, 0u);
    test_put_le16(raw, 166, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;
    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 0, 1, 0);

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 group pit-fall fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 group pit-fall fixture dispatches the approach event");
    if (!pit_case) {
        CHECK(test_get_le16(raw, 120) == (uint16_t)(4u << 10) &&
                  test_get_le16(raw, 122) == 0xfffeu &&
                  test_get_le16(raw, 124) == 0xfffeu &&
                  test_get_le16(raw, 158) == 40u,
              "F0202 prevents a non-levitating group from entering an open pit");
        event_index = find_queued_group_boundary(&profile);
        CHECK(event_index >= 0 && DM1_MAP_TIME_MAP(
                  profile.timeline_queue.events[event_index].map_time) == 0,
              "a group blocked by an open pit keeps its C37 behavior on the upper map");
        continue;
    }
    CHECK(test_get_le16(raw, 120) == 0xfffeu,
          "C37 group pit-fall removes the group from the original source");
    if (pit_case) {
        CHECK(test_get_le16(raw, 122) == (uint16_t)(4u << 10),
              "levitating group stays over the upper-map pit");
        CHECK(test_get_le16(raw, 124) == 0xfffeu && test_get_le16(raw, 158) == 40u,
              "levitation prevents lower-map ownership and fall damage");
        event_index = find_queued_group_boundary(&profile);
        CHECK(event_index >= 0 && DM1_MAP_TIME_MAP(
                  profile.timeline_queue.events[event_index].map_time) == 0,
              "levitating group continues behavior on upper map");
        continue;
    }
    CHECK(test_get_le16(raw, 122) == 0xfffeu,
          "C37 group pit-fall leaves the source pit thing-list empty");
    CHECK(test_get_le16(raw, 124) == (uint16_t)(4u << 10),
          "C37 group pit-fall links the group on the lower map target");
    CHECK(test_get_le16(raw, 152) == 0xfffeu,
          "C37 group pit-fall terminates the moved group chain");
    CHECK(test_get_le16(raw, 158) > 0 && test_get_le16(raw, 158) < 40u,
          "C37 group pit-fall applies bounded F0191 fall damage to survivors");
    CHECK(profile.audio_runtime.totalRequests == 1u &&
              profile.audio_runtime.pendingSoundIndex ==
                  CSB_V1_SOUND_MOVE_MUMMY_TROLIN_ANTMAN_STONE_GOLEM_GIGGLER_VEXIRK_DEMON,
          "C37 group pit-fall retains creature movement audio without teleporter BUZZ");
    event_index = find_queued_event_type(&profile,
                                         DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    CHECK(event_index >= 0 &&
              DM1_MAP_TIME_MAP(
                  profile.timeline_queue.events[event_index].map_time) == 1 &&
              profile.timeline_queue.events[event_index].b_mapX == 0 &&
              profile.timeline_queue.events[event_index].b_mapY == 1,
          "C37 group pit-fall requeues behavior from the lower map target");
    }

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    /* ReDMCSB DUNGEON.C F0154 needs global map offsets/levels for the
     * pit fall to resolve a lower target map. */
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[4] = 152;
    dungeon.thing_type_counts[4] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[dungeon.level_offsets[0] + real_format_square_offset(0, 1)] =
        (uint8_t)((2u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[1] + real_format_square_offset(0, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 0 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 3 * 2, 2);
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 0xfffeu);
    raw[156] = 5u;
    raw[157] = 0u;
    test_put_le16(raw, 158, 1u);
    test_put_le16(raw, 160, 0u);
    test_put_le16(raw, 162, 0u);
    test_put_le16(raw, 164, 0u);
    test_put_le16(raw, 166, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;
    seed_test_active_group_target(&profile, (uint16_t)(4u << 10),
                                  0, 0, 0, 1, 0);

    memset(&ev, 0, sizeof(ev));
    ev.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    ev.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    ev.priority = 234u;
    ev.b_mapX = 0;
    ev.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &ev) >= 0,
          "C37 lethal group pit-fall fixture queues the approach event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 lethal group pit-fall fixture dispatches the approach event");
    CHECK(test_get_le16(raw, 120) == (uint16_t)(4u << 10) &&
              test_get_le16(raw, 124) == 0xfffeu &&
              test_get_le16(raw, 152) != 0xffffu,
          "F0202 leaves a non-levitating creature on the upper side of an open pit");
    CHECK(count_queued_c37_at(&profile, 0, 0, 0) > 0,
          "a non-levitating creature blocked by an open pit retains C37 behavior");
}

static void test_c37_group_stair_transition(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[180];
    struct DM1_Event_V1 event;
    const uint16_t source_group = (uint16_t)(4u << 10);
    const uint16_t stair_exit_group = (uint16_t)((4u << 10) | (1u << 14));
    const uint16_t teleporter_thing = (uint16_t)(1u << 10);
    const int column_counts = 44 + 2 * 16;
    int thing_type = -1;
    int thing_size = 0;
    const uint8_t *group_record;

    printf("\n-- CSB C37 group stair transition through C05 --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 4;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[4] = 152;
    dungeon.thing_type_counts[4] = 1;

    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u); /* Open C05. */
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 2)] =
        (uint8_t)(3u << 5); /* Down stairs reached through the C05. */
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 2)] =
        (uint8_t)((3u << 5) | 0x04u); /* Up stairs at the lower landing. */
    raw[dungeon.level_offsets[1] + real_format_square_offset(2, 2)] = 0u;
    raw[dungeon.level_offsets[1] + real_format_square_offset(0, 2)] =
        (uint8_t)(1u << 5);

    /* The source group and open C05 each own one thing-list slot; reserve
     * the third slot for the lower map's west stair exit. */
    test_put_le16(raw, column_counts + 0 * 2, 0u);
    test_put_le16(raw, column_counts + 1 * 2, 0u);
    test_put_le16(raw, column_counts + 2 * 2, 2u);
    test_put_le16(raw, column_counts + 3 * 2, 2u);
    test_put_le16(raw, column_counts + 4 * 2, 3u);
    test_put_le16(raw, column_counts + 5 * 2, 3u);
    test_put_le16(raw, column_counts + 6 * 2, 3u);
    test_put_le16(raw, 120, source_group);
    test_put_le16(raw, 122, teleporter_thing);
    test_put_le16(raw, 124, 0xffffu);
    test_put_le16(raw, 126, 0xffffu);

    test_put_le16(raw, 136, 0xfffeu);
    test_put_le16(raw, 138,
                  (uint16_t)(1u | (2u << 5) | (1u << 13)));
    test_put_le16(raw, 140, 0u); /* Target map 0. */

    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 0u);
    raw[156] = 9u;
    raw[157] = 0u;
    test_put_le16(raw, 158, 40u);
    test_put_le16(raw, 160, 0u);
    test_put_le16(raw, 162, 0u);
    test_put_le16(raw, 164, 0u);
    test_put_le16(raw, 166, 0x0207u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 2;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 0;
    csb_v1_dungeon_set_current_level(0);
    seed_test_active_group_target(&profile, source_group,
                                  1, 0, 1, 1, 0);

    {
        int stair_x = 1;
        int stair_y = 2;
        int stair_map = csb_v1_dungeon_f0154_get_location_after_level_change_pc34(
            &dungeon, 0, 1, &stair_x, &stair_y);
        CHECK(stair_map == 1 && stair_x == 1 && stair_y == 2,
              "F0154 resolves the aligned lower-map stair coordinate");
        CHECK(csb_v1_dungeon_f0155_get_stairs_exit_direction_pc34(
                  &dungeon, 1, stair_x, stair_y) == 3,
              "F0155 selects the west exit from the lower stair landing");
    }

    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    event.priority = 234u;
    event.b_mapX = 1;
    event.b_mapY = 0;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "C37 stair fixture queues the source behavior event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C37 stair fixture dispatches the source group into its C05");
    CHECK(csb_v1_dungeon_get_first_thing(
              &dungeon, 0, 1, 0) == THING_ENDOFLIST &&
              csb_v1_dungeon_get_first_thing(
                  &dungeon, 0, 1, 1) == teleporter_thing &&
              csb_v1_dungeon_get_first_thing(
                  &dungeon, 0, 1, 2) == THING_ENDOFLIST,
          "F0267 leaves the C05 intact and removes the group from the upper route");
    CHECK(csb_v1_dungeon_get_first_thing(
              &dungeon, 1, 0, 2) == stair_exit_group,
          "F0154/F0155 move the group off the lower stairs onto its west exit");
    CHECK(csb_v1_teleporter_rotation_thing_cell_pc34_compat(
              (uint16_t)csb_v1_dungeon_get_first_thing(
                  &dungeon, 1, 0, 2)) == 1,
          "F0267 rotates the linked C04 Thing cell at the stair exit");
    group_record = csb_v1_dungeon_get_thing_record(
        &dungeon, stair_exit_group, &thing_type, NULL, &thing_size);
    CHECK(group_record && thing_type == CSB_V1_THING_TYPE_GROUP &&
              thing_size >= 16,
          "the stair-exiting group retains its authentic C04 record");
    CHECK(count_queued_c37_at(&profile, 1, 0, 2) > 0,
          "the group C37/aspect chain follows the lower-map stairs exit");
    CHECK(profile.active_group_state_count == 1 &&
              profile.active_group_state[0].group_thing == stair_exit_group &&
              profile.active_group_state[0].map_index == 1 &&
              profile.active_group_state[0].map_x == 0 &&
              profile.active_group_state[0].map_y == 2,
          "the active-group receipt follows the rotated stair exit Thing");
}

static void test_explosion_c25_persistent_smoke_requeues_until_depleted(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[96];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first_advance;
    const char *source_evidence;
    int slot = -1;

    printf("\n-- CSB C25 persistent smoke requeue --\n");

    source_evidence = csb_v1_runtime_source_evidence();
    CHECK(source_evidence &&
              strstr(source_evidence, "PROJEXPL.C: F0213_EXPLOSION_Create") &&
              strstr(source_evidence,
                     "PROJEXPL.C: F0220_EXPLOSION_ProcessEvent25_Explosion"),
          "CSB runtime evidence names F0213 create and F0220 C25 advance");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;

    memset(&input, 0, sizeof(input));
    input.explosionType = C040_EXPLOSION_SMOKE;
    input.attack = 96;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0 &&
              first_advance.kind == TIMELINE_EVENT_EXPLOSION_ADVANCE,
          "F0213 creates a live persistent explosion with a C25 advance event");
    queue_explosion_advance_event(&profile, &first_advance);

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 smoke first boundary tick reaches the scheduled C25 time");
    CHECK(profile.explosions.count == 1 &&
              profile.explosions.entries[slot].attack == 96 &&
              count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 1,
          "C25 smoke first boundary tick leaves the future event queued");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 smoke first advance dispatches at the scheduled boundary");
    CHECK(profile.explosions.count == 1 &&
              profile.explosions.entries[slot].attack == 56 &&
              profile.explosions.entries[slot].currentFrame == 1,
          "C25 smoke first advance decrements attack and writes back frame state");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 1,
          "C25 smoke first advance requeues the next C25 event");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 smoke second advance dispatches on the following boundary");
    CHECK(profile.explosions.count == 1 &&
              profile.explosions.entries[slot].attack == 16 &&
              profile.explosions.entries[slot].currentFrame == 2,
          "C25 smoke second advance decrements attack and keeps the slot live");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 1,
          "C25 smoke second advance requeues the final C25 event");

    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 smoke final advance dispatches after attack depletion");
    CHECK(profile.explosions.count == 0,
          "C25 smoke final advance despawns the depleted explosion");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 0,
          "C25 smoke final advance leaves no stale C25 event");
}

static void test_csb_f0324_c25_rejected_slots_advance_rng(void)
{
    uint32_t seeds[2] = {0, 0};
    int count;
    for (count = 1; count <= 2; ++count) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct ExplosionCreateInput_Compat input;
        struct TimelineEvent_Compat first;
        int slot = -1;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = profile.party_y = 1;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = count;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].Cell = 0;
        profile.party_state.Champions[1].CurrentHealth = 0;
        profile.candidate_champion_ordinal = 1;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 123u;
        memset(&input, 0, sizeof(input));
        input.explosionType = C007_EXPLOSION_POISON_CLOUD;
        input.attack = 40;
        input.mapIndex = 0;
        input.mapX = input.mapY = 1;
        input.cell = EXPLOSION_CELL_CENTERED;
        input.centered = 1;
        input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        input.ownerIndex = -1;
        input.creatorProjectileSlot = -1;
        CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
                  &slot, &first) && slot >= 0,
              "F0324 C25 fixture creates a poison cloud");
        if (slot < 0) continue;
        profile.explosions.entries[slot].sourceC25Priority =
            EXPLOSION_CSB_INITIAL_BURST_APPLIED_PC34;
        queue_explosion_advance_event(&profile, &first);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
                  csb_v1_runtime_tick_v1(&profile) == 1,
              "F0324 C25 poison cloud dispatches");
        CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
                  profile.champion_pending_damage[0] == 0,
              "F0321 rejects the candidate after the F0324 draw");
        seeds[count - 1] = profile.csbwin_random_seed;
    }
    CHECK(seeds[0] != seeds[1],
          "F0324 also draws for the extra dead party slot");
}

static void test_csb_f0321_normal_poison_cloud_rest(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    int slot = -1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.csbwin_party_sleeping = 1;
    memset(&input, 0, sizeof(input));
    input.explosionType = C007_EXPLOSION_POISON_CLOUD;
    input.attack = 40;
    input.mapIndex = 0;
    input.mapX = input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
              &slot, &first) && slot >= 0,
          "F0321 normal attack fixture creates poison cloud");
    if (slot < 0) return;
    queue_explosion_advance_event(&profile, &first);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "F0321 normal poison cloud dispatches");
    CHECK(profile.party_state.Champions[0].CurrentHealth < 100 &&
              profile.csbwin_party_sleeping,
          "F0321 normal damage does not wake the resting party");
}

static void test_csb_f0321_zero_lightning_wakes(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    int slot = -1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].ShieldStrength = 500;
    profile.csbwin_party_sleeping = 1;
    memset(&input, 0, sizeof(input));
    input.explosionType = C002_EXPLOSION_LIGHTNING_BOLT;
    input.attack = 0;
    input.mapIndex = 0;
    input.mapX = input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
              &slot, &first) && slot >= 0,
          "F0321 normal attack fixture creates poison cloud");
    if (slot < 0) return;
    queue_explosion_advance_event(&profile, &first);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "F0321 normal poison cloud dispatches");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
              !profile.csbwin_party_sleeping,
          "F0321 wakes after positive explosion even when armor scaling rounds to zero");
}

static void test_csb_f0321_canceled_fire_does_not_wake(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    int slot = -1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].ShieldStrength = 500;
    profile.csbwin_party_sleeping = 1;
    profile.party_state.FireShieldDefense = 500;
    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 0;
    input.mapIndex = 0;
    input.mapX = input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
              &slot, &first) && slot >= 0,
          "F0321 normal attack fixture creates fireball");
    if (slot < 0) return;
    queue_explosion_advance_event(&profile, &first);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "F0321 fireball dispatches");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
              profile.csbwin_party_sleeping,
          "F0321 fire canceled by elemental shield does not wake");
}

/* F0324 -> F0321 -> F0307 uses the actual current antifire,
 * including zero, rather than a synthetic default statistic. */
static int test_csb_fire_damage_with_antifire(int antifire)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first;
    int slot = -1;
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.variant_id = CSB_V1_VARIANT_AMIGA35_EN;
    profile.current_level = 0;
    profile.party_x = profile.party_y = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.Champions[0].CurrentHealth = 1000;
    profile.party_state.Champions[0].MaximumHealth = 1000;
    for (int i = 0; i < CSB_V1_STAT_COUNT; ++i)
        for (int j = 0; j < 3; ++j)
            profile.party_state.Champions[0].Statistics[i][j] = 30;
    profile.party_state.Champions[0].Statistics[
        CSB_V1_STAT_ANTIFIRE][CSB_V1_STAT_CUR] = (uint16_t)antifire;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 123u;
    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 100;
    input.mapIndex = 0;
    input.mapX = input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
              &slot, &first) && slot >= 0, "F0307 fireball created");
    if (slot < 0) return -1;
    queue_explosion_advance_event(&profile, &first);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "F0307 fireball dispatched");
    return 1000 - profile.party_state.Champions[0].CurrentHealth;
}

static void test_csb_f0307_zero_antifire(void)
{
    int zero = test_csb_fire_damage_with_antifire(0);
    int thirty = test_csb_fire_damage_with_antifire(30);
    CHECK(zero > thirty && thirty > 0,
          "F0307 fire damage uses zero current antifire");
}

static void test_explosion_c25_party_damage_and_group_hp_writeback(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first_advance;
    int slot = -1;
    uint16_t group_hp_before;
    uint16_t group_hp_after;
    uint16_t group_flags;
    int expected_fixed_cells[6] = {0};
    int expected_survivor_hp = 0;
    int i;

    printf("\n-- CSB C25 party/group damage writeback --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_dir = 0;
    profile.champion_count = 2;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 2;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 1;
    profile.party_state.Champions[0].MaximumHealth = 20;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[1].CurrentHealth = 500;
    profile.party_state.Champions[1].MaximumHealth = 500;
    profile.party_state.Champions[1].Attributes = 0;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MIN] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_CUR] = 30;
        profile.party_state.Champions[1].Statistics[i][CSB_V1_STAT_MAX] = 30;
    }

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 255;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 party fireball fixture creates an explosion slot");
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 party fireball reaches the scheduled boundary");
    profile.champion_pending_damage[1] = 7u;
    profile.champion_pending_wounds[1] = 0x20u;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 party fireball dispatches through the explosion handler");
    CHECK(profile.explosions.count == 0,
          "C25 party fireball despawns after one-shot advance");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 0 &&
              (profile.party_state.Champions[0].Attributes & 0x1000u),
          "C25 party fireball applies lethal F0324-style damage");
    CHECK(profile.party_state.LeaderIndex == 1 && profile.leader_index == 1,
          "C25 party fireball moves leadership to the next living champion");
    CHECK(profile.party_state.Champions[1].CurrentHealth < 500 &&
              profile.party_state.Champions[1].CurrentHealth > 0,
          "C25 party fireball damages the other living champion");
    CHECK(profile.champion_display_damage[1] ==
              (uint16_t)(500 - profile.party_state.Champions[1].CurrentHealth) &&
              profile.champion_display_damage[1] > 7u &&
              (profile.party_state.Champions[1].Wounds & 0x20u) &&
              profile.champion_pending_damage[1] == 0u &&
              profile.champion_pending_wounds[1] == 0u &&
              profile.party_state.Champions[1].HideDamageReceivedEventIndex >= 0,
          "C25 fireball combines with pending damage and wounds at F0320");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[14] = 98;
    dungeon.thing_type_counts[14] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(14u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 9u;
    raw[87] = 0xffu;
    test_put_le16(raw, 88, 300u);
    test_put_le16(raw, 96, 0u);
    /* ReDMCSB F0175 walks past the preceding C14 Thing until it finds C04. */
    test_put_le16(raw, 98, (uint16_t)(4u << 10));
    test_put_le16(raw, 100, THING_NONE);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    group_hp_before = (uint16_t)(raw[88] | ((uint16_t)raw[89] << 8));
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 group fireball fixture creates an explosion slot");
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 group fireball reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 group fireball dispatches through the explosion handler");
    group_hp_after = (uint16_t)(raw[88] | ((uint16_t)raw[89] << 8));
    CHECK(profile.explosions.count == 0,
          "C25 group fireball despawns after one-shot advance");
    CHECK(group_hp_after < group_hp_before,
          "C25 finds a C04 behind a preceding C14 and damages real-format GROUP.Health");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 2u;      /* Giggler: low F0190 fear resistance. */
    raw[87] = 0x04u;   /* slot0 cell0, slot1 cell1 */
    test_put_le16(raw, 88, 1u);
    test_put_le16(raw, 90, 500u);
    test_put_le16(raw, 96, (uint16_t)((1u << 5) | 6u)); /* two C6 creatures */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    /* Preserve the flee-branch fixture after F0191's descending damage draws. */
    profile.dungeon_seed = 0xC5B10701u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_item16_summary_count = 1u;
    profile.csbwin_item16_summary_total = 1u;
    profile.csbwin_item16[0].valid = 1;
    profile.csbwin_item16[0].monster_index = (uint16_t)(4u << 10);
    profile.csbwin_item16[0].current_x = 1u;
    profile.csbwin_item16[0].current_y = 1u;
    profile.csbwin_item16[0].ubyte5 = 0u;
    CHECK(csb_v1_runtime_materialize_csbwin_item16_summaries(&profile) == 1,
          "CSB C25 F0190 fear fixture materializes one ITEM16 active monster");
    CHECK(csb_v1_runtime_claim_csbwin_item16_ai_ownership(&profile) == 1,
          "CSB C25 F0190 fear fixture claims ITEM16 live AI ownership");

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 80;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 F0190 fear fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 F0190 fear fixture reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 F0190 fear fixture dispatches through the explosion handler");
    group_flags = (uint16_t)(raw[96] | ((uint16_t)raw[97] << 8));
    CHECK(((group_flags >> 5) & 0x03u) == 0u &&
              (group_flags & 0x000fu) == 5u,
          "C25 group partial kill applies F0190 fear flee behavior");
    CHECK(profile.csbwin_runtime_item16_count == 1u &&
              profile.csbwin_runtime_item16[0].delay_or_flee_timer > 0u &&
              profile.csbwin_item16[0].ubyte5 ==
                  profile.csbwin_runtime_item16[0].delay_or_flee_timer,
          "C25 F0190 fear writes DelayFleeingFromTarget to owned ITEM16 state");
    CHECK(profile.active_group_state_count == 1u &&
              profile.active_group_state[0].valid &&
              profile.active_group_state[0].group_thing ==
                  (uint16_t)(4u << 10) &&
              profile.active_group_state[0].delay_fleeing_from_target ==
                  profile.csbwin_runtime_item16[0].delay_or_flee_timer,
          "C25 F0190 fear writes DelayFleeingFromTarget to native active-group state");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[6] = 98;
    dungeon.thing_type_counts[6] = 4;
    dungeon.thing_data_bases[5] = 114;
    dungeon.thing_type_counts[5] = 3;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 18u;      /* Animated Armour: six fixed possession drops */
    raw[87] = 0x04u; /* slot0 cell0, slot1 cell1 */
    test_put_le16(raw, 88, 1u);
    test_put_le16(raw, 90, 500u);
    test_put_le16(raw, 96, (uint16_t)((1u << 5) | 6u)); /* two C6 creatures */
    for (i = 0; i < 4; ++i) {
        test_put_le16(raw, 98 + i * 4, 0xffffu);
    }
    for (i = 0; i < 3; ++i) {
        test_put_le16(raw, 114 + i * 4, 0xffffu);
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_seed = 0xC5B10740u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 0;
    profile.active_group_state_count = 1;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].cells = 0x04u;
    profile.active_group_state[0].directions =
        (uint16_t)((2u << 0) | (3u << 2));
    profile.active_group_state[0].aspect[0] = 0x81u;
    profile.active_group_state[0].aspect[1] = 0x42u;
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_0,
        1,
        1,
        100u);
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_1,
        1,
        1,
        100u);
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        1,
        1,
        100u);
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1,
        1,
        1,
        100u);

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 80;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 two-creature group fixture creates an explosion slot");
    {
        struct CellContentDigest_Compat digest = {0};
        struct ExplosionInstance_Compat next;
        struct ExplosionTickResult_Compat result;
        struct RngState_Compat rng;
        int attack;
        digest.sourceMapX = digest.destMapX = 1;
        digest.sourceMapY = digest.destMapY = 1;
        digest.sourceSquareType = digest.destSquareType = PROJECTILE_ELEMENT_CORRIDOR;
        digest.destTeleporterNewDirection = -1;
        digest.destDoorState = PROJECTILE_DOOR_STATE_NONE;
        digest.destHasCreatureGroup = 1;
        digest.destCreatureType = 18;
        digest.destCreatureCellMask = 15;
        F0730_COMBAT_RngInit_Compat(&rng, profile.dungeon_seed ^
            (uint32_t)profile.explosions.entries[slot].scheduledAtTick ^ 0x100u ^ 0x10000u);
        CHECK(F0822_EXPLOSION_Advance_Compat(&profile.explosions.entries[slot],
            &digest, profile.explosions.entries[slot].scheduledAtTick,
            &rng, &next, &result), "reference explosion attack advances caller RNG");
        attack = result.outActionGroup.rawAttackValue;
        /* F0191 damages slot 1 first, then kills slot 0 and enters F0186.
         * This asserts shared call ordering, not authentic global seed ownership. */
        expected_survivor_hp = 500 - (attack - ((attack >> 3) + 1) +
            F0732_COMBAT_RngRandom_Compat(&rng, ((attack >> 3) + 1) * 2));
        (void)F0732_COMBAT_RngRandom_Compat(&rng, ((attack >> 3) + 1) * 2);
        for (i = 0; i < 6; ++i)
            if (!F0732_COMBAT_RngRandom_Compat(&rng, 4))
                expected_fixed_cells[i] = F0732_COMBAT_RngRandom_Compat(&rng, 4);
    }
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_1) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1) == 1,
          "C25 two-creature fixture starts with queued aspect and attack events");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 two-creature group reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 two-creature group dispatches through the explosion handler");
    group_flags = (uint16_t)(raw[96] | ((uint16_t)raw[97] << 8));
    group_hp_after = (uint16_t)(raw[88] | ((uint16_t)raw[89] << 8));
    CHECK(((group_flags >> 5) & 0x03u) == 0u,
          "C25 group kill compacts real-format Count from two creatures to one");
    CHECK(group_hp_after > 0u && group_hp_after < 500u &&
              (uint16_t)(raw[90] | ((uint16_t)raw[91] << 8)) == 0u,
          "C25 group kill packs surviving Health down to slot 0");
    CHECK(group_hp_after == expected_survivor_hp,
          "F0191 damages last slot first and does not re-hit its compacted survivor");
    CHECK((raw[87] & 0x03u) == 1u,
          "C25 group kill packs surviving cell down to slot 0");
    CHECK(profile.active_group_state[0].cells == 0x01u &&
              profile.active_group_state[0].directions == 0x03u &&
              profile.active_group_state[0].aspect[0] == 0x42u &&
              profile.active_group_state[0].aspect[1] == 0u,
          "C25 group kill packs native active-group cells directions and aspect");
    CHECK((uint16_t)(raw[82] | ((uint16_t)raw[83] << 8)) != 0xfffeu &&
              ((uint16_t)(raw[82] | ((uint16_t)raw[83] << 8)) & 0x3c00u) ==
              (uint16_t)(6u << 10),
          "C25 group partial kill appends first fixed armour drop after group");
    {
        uint16_t thing = (uint16_t)(raw[82] | ((uint16_t)raw[83] << 8));
        for (i = 0; i < 6; ++i) {
            int type = (thing >> 10) & 15;
            int index = thing & 1023;
            int offset;
            CHECK((thing >> 14) == expected_fixed_cells[i],
                  "C25 fixed drops consume damage caller RNG without reseeding");
            if ((type != 5 && type != 6) || index >= dungeon.thing_type_counts[type]) {
                CHECK(0, "fixed drop chain remains within source pools");
                break;
            }
            offset = dungeon.thing_data_bases[type] + index * 4;
            thing = (uint16_t)(raw[offset] | ((uint16_t)raw[offset + 1] << 8));
        }
    }
    CHECK((uint16_t)(raw[100] | ((uint16_t)raw[101] << 8)) == 0x0129u,
          "C25 group partial kill materializes cursed animated-armour foot plate");
    CHECK((uint16_t)(raw[116] | ((uint16_t)raw[117] << 8)) == 0x010au,
          "C25 group partial kill materializes cursed animated-armour sword");
    {
        int sound = find_queued_event_type(&profile, DM1_EVENT_PLAY_SOUND);
        CHECK(profile.audio_runtime.totalImmediatePlays == 0u &&
                  sound >= 0 &&
                  profile.timeline_queue.events[sound].c_effect ==
                      CSB_V1_SOUND_METALLIC_THUD &&
                  DM1_MAP_TIME_TIME(profile.timeline_queue.events[sound].map_time) ==
                      profile.game_time,
              "F0190/F0186 queues the fixed-drop thud one tick later");
    }
    slot = find_live_explosion_type(&profile, C040_EXPLOSION_SMOKE);
    CHECK(slot >= 0 &&
              profile.explosions.entries[slot].attack == 110 &&
              profile.explosions.entries[slot].mapX == 1 &&
              profile.explosions.entries[slot].mapY == 1 &&
              profile.explosions.entries[slot].cell == 0,
          "C25 group kill creates F0190 death smoke at killed creature cell");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 1,
          "C25 group kill schedules the F0190 smoke advance event");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_1) == 0 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1 &&
              count_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1) == 0,
          "C25 group kill deletes killed-slot events and reindexes survivor events");
    CHECK(find_queued_event_type(&profile, DM1_EVENT_UPDATE_ASPECT_CREATURE_0) >= 0 &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[
                      find_queued_event_type(
                          &profile,
                          DM1_EVENT_UPDATE_ASPECT_CREATURE_0)].map_time) == 100u &&
              find_queued_event_type(&profile, DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) >= 0 &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[
                      find_queued_event_type(
                          &profile,
                          DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0)].map_time) == 100u,
          "C25 group kill preserves future timing for reindexed survivor events");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[3] = 112;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[1] = 98;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 104;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[real_format_square_offset(2, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 112, (uint16_t)(4u << 10)); /* C03 before C04 */
    test_put_le16(raw, 114, DM1_SENSOR_FLOOR_CREATURE);
    test_put_le16(raw, 116, (uint16_t)((DM1_EFFECT_HOLD << 3) | (3 << 7)));
    test_put_le16(raw, 118, (uint16_t)((1 << 6) | (1 << 11)));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 82, (uint16_t)(1u << 10));
    test_put_le16(raw, 84, (uint16_t)(5u << 10)); /* carried weapon slot */
    raw[86] = 9u;
    raw[87] = 0xffu;
    test_put_le16(raw, 88, 1u);
    test_put_le16(raw, 96, 0u);
    test_put_le16(raw, 98, 0xfffeu);
    test_put_le16(raw, 100, (uint16_t)(2u | (1u << 5) | (1u << 10) | (2u << 13)));
    test_put_le16(raw, 102, 0u);
    test_put_le16(raw, 104, 0xfffeu);
    test_put_le16(raw, 106, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.variant_id = CSB_V1_VARIANT_ST21_EN;
    profile.dungeon_seed = 0xC5B10738u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 0;
    queue_future_creature_event(
        &profile,
        DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        1,
        1,
        100u);
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
        1,
        1,
        100u);
    queue_future_creature_event(
        &profile,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0,
        1,
        1,
        100u);
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 1 &&
              count_queued_event_type(&profile,
                                      DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 1 &&
              count_queued_event_type(&profile,
                                      DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 1,
          "C25 final-creature fixture starts with queued C29/C37/C38 group events");

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 final-creature group fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature group reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature group dispatches through the explosion handler");
    CHECK(((uint16_t)(raw[66] | ((uint16_t)raw[67] << 8)) & 0x3fffu) ==
              (uint16_t)(3u << 10) &&
              test_get_le16(raw, 112) == (uint16_t)(1u << 10),
          "C25 final group kill preserves the sensor and teleporter");
    CHECK(((uint16_t)(raw[68] | ((uint16_t)raw[69] << 8)) & 0x3fffu) ==
              (uint16_t)(5u << 10),
          "C25 final group kill moves carried slot thing through the teleporter target");
    CHECK((uint16_t)(raw[82] | ((uint16_t)raw[83] << 8)) == 0xffffu,
          "C25 final group kill marks the real-format group record unused");
    CHECK((uint16_t)(raw[84] | ((uint16_t)raw[85] << 8)) == 0xfffeu,
          "C25 final group kill clears the real-format group Slot chain");
    CHECK((uint16_t)(raw[98] | ((uint16_t)raw[99] << 8)) == 0xfffeu,
          "C25 final group kill leaves the C05 teleporter chain terminated");
    CHECK((uint16_t)(raw[104] | ((uint16_t)raw[105] << 8)) == 0xfffeu,
          "C25 final group kill terminates the dropped carried thing chain");
    {
        int sound_count = 0;
        for (int j = 0; j < profile.timeline_queue.eventCount; ++j) {
            int index = profile.timeline_queue.timeline[j];
            const struct DM1_Event_V1 *event = &profile.timeline_queue.events[index];
            if (event->type == DM1_EVENT_PLAY_SOUND &&
                event->c_effect == CSB_V1_SOUND_METALLIC_THUD &&
                DM1_MAP_TIME_TIME(event->map_time) == profile.game_time)
                ++sound_count;
        }
        CHECK(profile.audio_runtime.totalImmediatePlays == 0u && sound_count == 2,
              "F0190/F0186 and F0188 queue both drop thuds one tick later");
    }
    {
        int sensor_event = find_queued_event_type(&profile, DM1_EVENT_TELEPORTER);
        CHECK(sensor_event >= 0 &&
                  profile.timeline_queue.events[sensor_event].c_effect == DM1_EFFECT_CLEAR &&
                  DM1_MAP_TIME_TIME(profile.timeline_queue.events[sensor_event].map_time) ==
                      profile.game_time + 2u,
              "F0189/F0267 releases the creature HOLD sensor after removing C04");
    }
    CHECK(count_queued_event_type(&profile,
                                  DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE) == 0 &&
              count_queued_event_type(&profile,
                                      DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0 &&
              count_queued_event_type(&profile,
                                      DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0) == 0,
          "C25 final group kill deletes stale C29..C41 group events");
    slot = find_live_explosion_type(&profile, C040_EXPLOSION_SMOKE);
    CHECK(slot >= 0 &&
              profile.explosions.entries[slot].attack == 255 &&
              profile.explosions.entries[slot].cell == EXPLOSION_CELL_CENTERED,
          "C25 final group kill creates centered F0190 death smoke");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 1,
          "C25 final group kill schedules the centered death-smoke advance");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[4] = 152;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 168;
    dungeon.thing_type_counts[5] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 1 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 4 * 2, 1);
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 136, 0xfffeu);
    test_put_le16(raw, 138,
                  (uint16_t)(1u | (1u << 5) | (2u << 13)));
    test_put_le16(raw, 140, (uint16_t)(1u << 8));
    test_put_le16(raw, 152, (uint16_t)(1u << 10));
    test_put_le16(raw, 154, (uint16_t)(5u << 10)); /* carried weapon slot */
    raw[156] = 9u;
    raw[157] = 0xffu;
    test_put_le16(raw, 158, 1u);
    test_put_le16(raw, 166, 0u);
    test_put_le16(raw, 168, 0xfffeu);
    test_put_le16(raw, 170, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_seed = 0xC5B1073Cu;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 cross-map object teleporter fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 cross-map object teleporter reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 cross-map object teleporter dispatches through the explosion handler");
    CHECK((test_get_le16(raw, 120) & 0x3fffu) == (uint16_t)(1u << 10),
          "C25 cross-map object teleporter leaves the source C05 on map 0");
    CHECK((test_get_le16(raw, 122) & 0x3fffu) == (uint16_t)(5u << 10),
          "C25 cross-map object teleporter moves the carried thing to map 1");
    CHECK(test_get_le16(raw, 152) == 0xffffu,
          "C25 cross-map object teleporter marks the real-format group record unused");
    CHECK(test_get_le16(raw, 154) == 0xfffeu,
          "C25 cross-map object teleporter clears the real-format group Slot chain");
    CHECK(test_get_le16(raw, 136) == 0xfffeu,
          "C25 cross-map object teleporter leaves the source C05 chain terminated");
    CHECK(test_get_le16(raw, 168) == 0xfffeu,
          "C25 cross-map object teleporter terminates the moved carried thing chain");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    /* ReDMCSB DUNGEON.C F0154 needs global map offsets/levels for the
     * pit/stairs drop to resolve a lower target map. */
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 116;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 132;
    dungeon.thing_type_counts[5] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)((2u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 1 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 4 * 2, 1);
    test_put_le16(raw, 100, (uint16_t)(4u << 10));
    test_put_le16(raw, 102, 0xfffeu);
    test_put_le16(raw, 116, 0xfffeu);
    test_put_le16(raw, 118, (uint16_t)(5u << 10)); /* carried weapon slot */
    raw[120] = 9u;
    raw[121] = 0xffu;
    test_put_le16(raw, 122, 1u);
    test_put_le16(raw, 130, 0u);
    test_put_le16(raw, 132, 0xfffeu);
    test_put_le16(raw, 134, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_seed = 0xC5B10739u;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 final-creature pit-drop fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature pit-drop reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature pit-drop dispatches through the explosion handler");
    CHECK(test_get_le16(raw, 100) == 0xfffeu,
          "C25 final group pit drop leaves the source pit thing-list empty");
    CHECK((test_get_le16(raw, 102) & 0x3fffu) == (uint16_t)(5u << 10),
          "C25 final group pit drop moves carried slot thing to the lower level");
    CHECK(test_get_le16(raw, 116) == 0xffffu,
          "C25 final group pit drop marks the real-format group record unused");
    CHECK(test_get_le16(raw, 118) == 0xfffeu,
          "C25 final group pit drop clears the real-format group Slot chain");
    CHECK(test_get_le16(raw, 132) == 0xfffeu,
          "C25 final group pit drop terminates the fallen carried thing chain");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 3;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    dungeon.level_widths[2] = 3;
    dungeon.level_heights[2] = 3;
    dungeon.level_offsets[2] = 18;
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.map_levels[2] = 1;
    dungeon.map_offset_x[0] = 4;
    dungeon.map_offset_y[0] = 4;
    dungeon.map_offset_x[1] = 20;
    dungeon.map_offset_y[1] = 20;
    dungeon.map_offset_x[2] = 4;
    dungeon.map_offset_y[2] = 4;
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 136;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 152;
    dungeon.thing_type_counts[5] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)((2u << 5) | 0x10u | 0x08u);
    raw[dungeon.level_offsets[2] + real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 1 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 7 * 2, 1);
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, 0xfffeu);
    test_put_le16(raw, 136, 0xfffeu);
    test_put_le16(raw, 138, (uint16_t)(5u << 10)); /* carried weapon slot */
    raw[140] = 9u;
    raw[141] = 0xffu;
    test_put_le16(raw, 142, 1u);
    test_put_le16(raw, 150, 0u);
    test_put_le16(raw, 152, 0xfffeu);
    test_put_le16(raw, 154, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_seed = 0xC5B1073Bu;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 offset-map pit-drop fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 offset-map pit-drop reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 offset-map pit-drop dispatches through the explosion handler");
    CHECK(test_get_le16(raw, 120) == 0xfffeu,
          "C25 offset-map pit drop leaves the source pit thing-list empty");
    CHECK((test_get_le16(raw, 122) & 0x3fffu) == (uint16_t)(5u << 10),
          "C25 offset-map pit drop chooses the F0154 target map, not map_index+1");
    CHECK(test_get_le16(raw, 136) == 0xffffu,
          "C25 offset-map pit drop marks the real-format group record unused");
    CHECK(test_get_le16(raw, 138) == 0xfffeu,
          "C25 offset-map pit drop clears the real-format group Slot chain");
    CHECK(test_get_le16(raw, 152) == 0xfffeu,
          "C25 offset-map pit drop terminates the moved carried thing chain");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_count = 2;
    dungeon.level_widths[1] = 3;
    dungeon.level_heights[1] = 3;
    dungeon.level_offsets[1] = 9;
    /* ReDMCSB DUNGEON.C F0154 needs global map offsets/levels for the
     * pit/stairs drop to resolve a lower target map. */
    dungeon.map_levels[0] = 0;
    dungeon.map_levels[1] = 1;
    dungeon.square_first_thing_base = 100;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[4] = 116;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 132;
    dungeon.thing_type_counts[5] = 1;
    raw[dungeon.level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)((3u << 5) | 0x10u); /* stairs down, NS oriented */
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)(3u << 5); /* lower stairs; east side is open */
    raw[dungeon.level_offsets[1] + real_format_square_offset(2, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 1 * 2, 0);
    test_put_le16(raw, 44 + dungeon.level_count * 16 + 5 * 2, 1);
    test_put_le16(raw, 100, (uint16_t)(4u << 10));
    test_put_le16(raw, 102, 0xfffeu);
    test_put_le16(raw, 116, 0xfffeu);
    test_put_le16(raw, 118, (uint16_t)(5u << 10)); /* carried weapon slot */
    raw[120] = 9u;
    raw[121] = 0xffu;
    test_put_le16(raw, 122, 1u);
    test_put_le16(raw, 130, 0u);
    test_put_le16(raw, 132, 0xfffeu);
    test_put_le16(raw, 134, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_seed = 0xC5B1073Au;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    slot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 final-creature stairs-drop fixture creates an explosion slot");
    seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature stairs-drop reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 final-creature stairs-drop dispatches through the explosion handler");
    CHECK(test_get_le16(raw, 100) == 0xfffeu,
          "C25 final group stairs drop leaves the source stairs thing-list empty");
    CHECK((test_get_le16(raw, 102) & 0x3fffu) == (uint16_t)(5u << 10),
          "C25 final group stairs drop moves carried slot thing to the lower exit square");
    CHECK(test_get_le16(raw, 116) == 0xffffu,
          "C25 final group stairs drop marks the real-format group record unused");
    CHECK(test_get_le16(raw, 118) == 0xfffeu,
          "C25 final group stairs drop clears the real-format group Slot chain");
    CHECK(test_get_le16(raw, 132) == 0xfffeu,
          "C25 final group stairs drop terminates the moved carried thing chain");
}

static void test_f0190_death_transaction_rolls_back_bad_slot_chain(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    uint8_t before[sizeof(raw)];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first_advance;
    int slot = -1;

    printf("\n-- CSB F0190 transactional death rollback --\n");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 98;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0u);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, (uint16_t)(5u << 10));
    raw[86] = 9u;
    raw[87] = 0xffu;
    test_put_le16(raw, 88, 1u);
    test_put_le16(raw, 96, 0u);
    /* A C05 record whose Next points outside its type pool.  F0188 reaches
     * the invalid successor only after it has staged the first floor drop. */
    test_put_le16(raw, 98, 0x1fffu);
    test_put_le16(raw, 100, 27u);
    memcpy(before, raw, sizeof(raw));

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 160;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input, &profile.explosions, &slot, &first_advance) == 1 &&
              slot == 0,
          "F0190 rollback fixture creates a source C25 impact");
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "F0190 rollback fixture reaches the lethal C25 boundary");
    CHECK(memcmp(raw, before, sizeof(raw)) == 0,
          "F0190 rejects malformed C04 Slot ownership without partial drops");
    CHECK(find_live_explosion_type(&profile, C040_EXPLOSION_SMOKE) < 0 &&
              count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 0,
          "F0190 rollback removes staged C15 smoke and C14 follow-up state");
    /* A valid carried chain must consume the same damage stream, rather
     * than a coordinate-derived F0188 seed. This is a source-shaped fixture. */
    for (int seed = 1; seed <= 9; ++seed) {
        struct CellContentDigest_Compat digest = {0};
        struct ExplosionInstance_Compat next;
        struct ExplosionTickResult_Compat result;
        struct RngState_Compat rng;
        int expected_cell, attack;
        uint16_t first;
        memcpy(raw, before, sizeof(raw));
        test_put_le16(raw, 98, 0xfffeu);
        if (seed == 9) raw[86] = 23u; /* G0243 Lord Chaos: Defense=255. */
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.dungeon_seed = (uint32_t)seed;
        slot = -1;
        CHECK(F0821_EXPLOSION_Create_Compat(&input, &profile.explosions,
            &slot, &first_advance) == 1, "carried drop fixture creates impact");
        digest.sourceMapX = digest.destMapX = 1;
        digest.sourceMapY = digest.destMapY = 1;
        digest.sourceSquareType = digest.destSquareType = PROJECTILE_ELEMENT_CORRIDOR;
        digest.destTeleporterNewDirection = -1;
        digest.destDoorState = PROJECTILE_DOOR_STATE_NONE;
        digest.destHasCreatureGroup = 1;
        digest.destCreatureType = raw[86];
        digest.destCreatureCellMask = 15;
        F0730_COMBAT_RngInit_Compat(&rng, (uint32_t)seed ^
            (uint32_t)profile.explosions.entries[slot].scheduledAtTick ^ 0x100u ^ 0x10000u);
        CHECK(F0822_EXPLOSION_Advance_Compat(&profile.explosions.entries[slot],
            &digest, profile.explosions.entries[slot].scheduledAtTick,
            &rng, &next, &result), "carried-drop reference advances attack stream");
        attack = result.outActionGroup.rawAttackValue;
        (void)F0732_COMBAT_RngRandom_Compat(&rng, ((attack >> 3) + 1) * 2);
        expected_cell = F0732_COMBAT_RngRandom_Compat(&rng, 4);
        seed_csb_c25_damage_fixture(&profile, &input, &first_advance);
        queue_explosion_advance_event(&profile, &first_advance);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1, "carried drop death dispatches");
        if (seed == 9) {
            CHECK(raw[88] == 1u && raw[89] == 0u,
                  "F0190 damage immunity preserves health");
            CHECK(raw[84] == 0u && raw[85] == 0x14u && raw[82] == 0xfeu,
                  "immune group retains carried weapon without floor drops");
            CHECK(find_live_explosion_type(&profile, C040_EXPLOSION_SMOKE) < 0,
                  "immune group produces no death smoke");
            continue;
        }
        first = (uint16_t)(raw[66] | ((uint16_t)raw[67] << 8));
        CHECK((first & 0x3fffu) == (5u << 10), "carried weapon is the floor chain owner");
        CHECK((first >> 14) == expected_cell, "F0188 continues caller RNG without reseeding");
        CHECK(raw[98] == 0xfeu && raw[99] == 0xffu, "carried drop retains terminal Next");
    }
}

static void test_explosion_c25_door_destruction_writeback(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[9];
    struct ExplosionCreateInput_Compat input;
    struct TimelineEvent_Compat first_advance;
    int slot = -1;

    printf("\n-- CSB C25 door destruction writeback --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 1)] = (uint8_t)((4u << 5) | 4u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;

    memset(&input, 0, sizeof(input));
    input.explosionType = C000_EXPLOSION_FIREBALL;
    input.attack = 200;
    input.mapIndex = 0;
    input.mapX = 1;
    input.mapY = 1;
    input.cell = EXPLOSION_CELL_CENTERED;
    input.centered = 1;
    input.currentTick = 0;
    input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    input.ownerIndex = -1;
    input.creatorProjectileSlot = -1;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &input,
              &profile.explosions,
              &slot,
              &first_advance) == 1 &&
              slot == 0,
          "CSB C25 door fireball fixture creates an explosion slot");
    queue_explosion_advance_event(&profile, &first_advance);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 door fireball reaches the scheduled boundary");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 door fireball dispatches through the explosion handler");
    CHECK(profile.explosions.count == 0,
          "C25 door fireball despawns after one-shot advance");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_DOOR_DESTRUCTION) == 1,
          "C25 door fireball queues a C02 door destruction event");
    CHECK((raw[real_format_square_offset(1, 1)] & 0x07u) == 4u,
          "C25 door fireball leaves the closed door unchanged before C02");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C02 door destruction event dispatches on the next tick");
    CHECK((raw[real_format_square_offset(1, 1)] & 0x07u) == 5u,
          "C02 door destruction mutates the real-format door state to destroyed");
}

static void test_runtime_save_roundtrips_projectiles_and_explosions(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_RuntimeProfile loaded;
    struct ProjectileCreateInput_Compat projectile_input;
    struct TimelineEvent_Compat first_move;
    struct ExplosionCreateInput_Compat explosion_input;
    struct TimelineEvent_Compat first_advance;
    CSB_V1_SaveHeader saved_header;
    char path[1024];
    const char *scratch = getenv("TMPDIR");
    int projectile_slot = -1;
    int explosion_slot = -1;

    printf("\n-- CSB runtime save projectile/explosion persistence --\n");
    if (!scratch || !scratch[0]) scratch = ".";
    if (snprintf(path, sizeof(path), "%s/firestaff_csb_runtime_projectile_explosion_roundtrip.fsav",
                 scratch) >= (int)sizeof(path)) {
        CHECK(0, "save regression scratch path fits its bounded buffer");
        return;
    }

    remove(path);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_game_id = 0x731u;
    profile.dungeon_seed = 0xC5B10731u;
    profile.party_x = 2;
    profile.party_y = 3;
    profile.party_z = 1;
    profile.party_dir = CSB_V1_DIR_EAST;
    profile.current_level = 5;
    profile.game_time = 42u;
    profile.timeline_queue.gameTick = profile.game_time;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 5;
    profile.active_group_state[0].map_x = 2;
    profile.active_group_state[0].map_y = 3;
    profile.active_group_state[0].cells = 0xffu;
    profile.active_group_state[0].directions = 0x0055u;
    profile.active_group_state[0].prior_map_x = 1;
    profile.active_group_state[0].prior_map_y = 3;
    profile.active_group_state[0].home_map_x = 2;
    profile.active_group_state[0].home_map_y = 2;
    profile.active_group_state[0].last_move_time = 41u;
    /* Native ACTIVE_GROUP stores unsigned bytes. Its 0xff sentinel is
     * represented as -1 by the native decoder; other untouched bytes may
     * exceed the map bounds before F0209 establishes a target. */
    profile.active_group_state[0].target_map_x = -1;
    profile.active_group_state[0].target_map_y = 254;
    profile.active_group_state[0].aspect[0] = 0x80u;
    profile.active_group_state[0].aspect[1] = 0x41u;
    profile.active_group_state[0].aspect[2] = 0x02u;
    profile.active_group_state[0].aspect[3] = 0x03u;
    profile.active_group_state[0].delay_fleeing_from_target = 77u;

    memset(&projectile_input, 0, sizeof(projectile_input));
    projectile_input.category = PROJECTILE_CATEGORY_MAGICAL;
    projectile_input.subtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
    projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    projectile_input.ownerIndex = 7;
    projectile_input.mapIndex = 0;
    projectile_input.mapX = 1;
    projectile_input.mapY = 2;
    projectile_input.cell = 3;
    projectile_input.direction = 1;
    projectile_input.kineticEnergy = 22;
    projectile_input.attack = 88;
    projectile_input.launcherStrength = 99;
    projectile_input.stepEnergy = 5;
    projectile_input.currentTick = (int)profile.game_time;
    projectile_input.associatedThing = C002_EXPLOSION_LIGHTNING_BOLT;
    projectile_input.firstMoveGraceFlag = 0;
    CHECK(F0810_PROJECTILE_Create_Compat(
              &projectile_input,
              &profile.projectiles,
              &projectile_slot,
              &first_move) == 1 &&
              projectile_slot == 0,
          "CSB runtime save fixture creates a live projectile");
    (void)first_move;

    memset(&explosion_input, 0, sizeof(explosion_input));
    explosion_input.explosionType = C040_EXPLOSION_SMOKE;
    explosion_input.attack = 96;
    explosion_input.mapIndex = 0;
    explosion_input.mapX = 1;
    explosion_input.mapY = 1;
    explosion_input.cell = EXPLOSION_CELL_CENTERED;
    explosion_input.centered = 1;
    explosion_input.currentTick = (int)profile.game_time;
    explosion_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
    explosion_input.ownerIndex = 7;
    explosion_input.creatorProjectileSlot = projectile_slot;
    CHECK(F0821_EXPLOSION_Create_Compat(
              &explosion_input,
              &profile.explosions,
              &explosion_slot,
              &first_advance) == 1 &&
              explosion_slot == 0,
          "CSB runtime save fixture creates a live explosion");
    queue_explosion_advance_event(&profile, &first_advance);

    CHECK(csb_v1_runtime_save_game_to_path(&profile, path) == 0,
          "CSB runtime save writes projectile/explosion state");
    memset(&saved_header, 0, sizeof(saved_header));
    CHECK(csb_v1_load_game(path, NULL, 0, &saved_header) ==
              CSB_V1_LOAD_OK &&
              saved_header.PartyMapZ == 5,
          "CSB runtime save header writes active current level");
    csb_v1_runtime_init(&loaded, NULL);
    CHECK(csb_v1_runtime_load_game_from_path(&loaded, path) == 0,
          "CSB runtime load accepts projectile/explosion save state");
    CHECK(loaded.current_level == 5 && loaded.party_z == 1,
          "CSB runtime load preserves payload current level separately from legacy party_z");
    CHECK(loaded.projectiles.count == 1 &&
              loaded.projectiles.entries[projectile_slot].reserved3 != 0 &&
              loaded.projectiles.entries[projectile_slot].projectileSubtype ==
                  PROJECTILE_SUBTYPE_LIGHTNING_BOLT &&
              loaded.projectiles.entries[projectile_slot].mapX == 1 &&
              loaded.projectiles.entries[projectile_slot].mapY == 2 &&
              loaded.projectiles.entries[projectile_slot].attack == 88,
          "CSB runtime load restores live projectile slot state");
    CHECK(loaded.explosions.count == 1 &&
              loaded.explosions.entries[explosion_slot].reserved0 != 0 &&
              loaded.explosions.entries[explosion_slot].explosionType ==
                  C040_EXPLOSION_SMOKE &&
              loaded.explosions.entries[explosion_slot].attack == 96 &&
              loaded.explosions.entries[explosion_slot].creatorProjectileSlot ==
                  projectile_slot,
          "CSB runtime load restores live explosion slot state");
    CHECK(loaded.active_group_state_count == 1u &&
              loaded.active_group_state[0].valid &&
              loaded.active_group_state[0].group_thing ==
                  (uint16_t)(4u << 10) &&
              loaded.active_group_state[0].map_index == 5 &&
              loaded.active_group_state[0].cells == 0xffu &&
              loaded.active_group_state[0].directions == 0x0055u &&
              loaded.active_group_state[0].prior_map_x == 1 &&
              loaded.active_group_state[0].home_map_y == 2 &&
              loaded.active_group_state[0].last_move_time == 41u &&
              loaded.active_group_state[0].target_map_x == -1 &&
              loaded.active_group_state[0].target_map_y == 254 &&
              loaded.active_group_state[0].aspect[0] == 0x80u &&
              loaded.active_group_state[0].aspect[1] == 0x41u &&
              loaded.active_group_state[0].aspect[2] == 0x02u &&
              loaded.active_group_state[0].aspect[3] == 0x03u &&
              loaded.active_group_state[0].delay_fleeing_from_target == 77u,
          "CSB runtime load restores native active-group side state");
    CHECK(count_queued_event_type(&loaded, DM1_EVENT_EXPLOSION) == 1,
          "CSB runtime load preserves queued C25 explosion event");
    remove(path);
}

static void test_timeline_wall_gate_and_generator_sensor_mutations(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    uint16_t type_data;

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        1,
        0,
        (uint8_t)(1u << 5),
        (uint16_t)(12u << 7), /* disabled sensor preserving generator data */
        0,
        0);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_event(
        &profile,
        DM1_EVENT_ENABLE_GROUP_GENERATOR,
        DM1_EFFECT_SET,
        1,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C65 enable-generator event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x007fu) == 6u && (type_data >> 7) == 12u,
          "C65 mutates the first disabled sensor back to C006 and preserves data");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        0,
        (uint8_t)(0u << 5),
        (uint16_t)((0x10u << 7) | 5u), /* C005 gate, ref mask bit 0 */
        (uint16_t)(DM1_EFFECT_HOLD << 3),
        make_sensor_target(1, 0, 0));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 4u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        0,
        0,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall gate event fires and mutates the sensor record");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data >> 7) == 0x11u,
          "C005 wall gate SET records the current mask bit");
    CHECK(profile.timeline_queue.eventCount == 1,
          "matching C005 HOLD gate queues one remote square effect");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x07u) == 3u,
          "remote wall-gate effect reaches the target door in the same tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "door animation continues on the next tick");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        0,
        (uint8_t)(0u << 5),
        (uint16_t)((0x10u << 7) | 5u), /* C005 gate, ref mask bit 0 */
        (uint16_t)((1u << 2) | (DM1_EFFECT_SET << 3) | (1u << 11)),
        (uint16_t)((DM1_EFFECT_TOGGLE << 4) | 0xbu));
    dungeon.thing_type_counts[3] = 2;
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 1u));
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78, (uint16_t)((0x10u << 7) | 5u));
    test_put_le16(raw, 80, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 82, make_sensor_target(1, 0, 0));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        0,
        0,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall local-effect gate event fires on the current tick");
    CHECK(test_get_le16(raw, 66) == (uint16_t)((3u << 10) | 1u) &&
              test_get_le16(raw, 68) == 0xfffeu &&
              test_get_le16(raw, 76) == (uint16_t)(3u << 10),
          "C06 wall local-effect gate rotates same-cell sensors");
    CHECK((test_get_le16(raw, 70) & 0x007fu) == 0u,
          "C06 wall local-effect once-only gate disables the triggering sensor");
    /* ReDMCSB TIMELINE.C F0248 walks every C005 on the square before its
     * terminal F0271 rotation. The next, non-local gate is therefore still
     * entitled to enqueue its own remote effect; local rotation is not a
     * short-circuit for later sensors. */
    CHECK(profile.last_timeline_dispatch.count >= 2 &&
          profile.last_timeline_dispatch.records[1].eventType == DM1_EVENT_WALL,
          "C06 local gate preserves and dispatches the later wall gate's remote effect");

    make_real_format_wall_text_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        2,
        0x0000u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        0,
        0,
        2);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall text SET event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x0001u) == 0x0001u,
          "C06 wall text SET marks same-cell textstring visible");

    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_CLEAR,
        0,
        0,
        2);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall text CLEAR event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x0001u) == 0u,
          "C06 wall text CLEAR hides same-cell textstring");

    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_TOGGLE,
        0,
        0,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall text wrong-cell TOGGLE event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x0001u) == 0u,
          "C06 wall text ignores textstrings on other wall cells");

    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_TOGGLE,
        0,
        0,
        2);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall text same-cell TOGGLE event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x0001u) == 0x0001u,
          "C06 wall text TOGGLE flips same-cell visibility");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        1,
        (uint8_t)(0u << 5),
        (uint16_t)((2u << 7) |
                   DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_EXPLOSION),
        (uint16_t)(1u << 2),
        (uint16_t)(((7u | (9u << 8)) << 4) | 0xbu));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        0,
        1,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall C010 launcher event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x007fu) == 0u,
          "C06 once-only launcher disables the source sensor type");
    CHECK(profile.projectiles.count == 2,
          "C06 double explosion launcher creates two CSB runtime projectiles");
    CHECK(profile.projectiles.entries[0].projectileSubtype ==
              PROJECTILE_SUBTYPE_LIGHTNING_BOLT &&
              profile.projectiles.entries[1].projectileSubtype ==
              PROJECTILE_SUBTYPE_LIGHTNING_BOLT,
          "C06 launcher maps explosion thing data to lightning projectile subtype");
    CHECK(profile.projectiles.entries[0].ownerKind == PROJECTILE_OWNER_LAUNCHER &&
              profile.projectiles.entries[1].ownerKind == PROJECTILE_OWNER_LAUNCHER,
          "C06 launcher projectiles are owned by the launcher boundary");
    CHECK(profile.projectiles.entries[0].mapX == 0 &&
              profile.projectiles.entries[0].mapY == 0 &&
              profile.projectiles.entries[0].direction == 0,
          "C06 launcher projectile starts one square in front of the wall cell");
    CHECK(profile.projectiles.entries[0].cell == 2 &&
              profile.projectiles.entries[1].cell == 3,
          "C06 double launcher uses opposite and next projectile cells");
    CHECK(profile.projectiles.entries[0].kineticEnergy == 7 &&
              profile.projectiles.entries[0].stepEnergy == 9 &&
              profile.projectiles.entries[0].attack == 100,
          "C06 launcher carries kinetic, step, and attack values into F0810 state");
    CHECK(profile.projectiles.entries[0].firstMoveGraceFlag == 0 &&
              profile.projectiles.entries[1].firstMoveGraceFlag == 0,
          "C06 launcher projectiles use C49 immediate-impact movement");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 2,
          "C06 launcher schedules one C49 movement event per projectile");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        1,
        0,
        (uint8_t)(0u << 5),
        (uint16_t)((51u << 7) |
                   DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_NEW_OBJ),
        (uint16_t)(1u << 2),
        (uint16_t)(((6u | (8u << 8)) << 4) | 0xdu));
    dungeon.thing_data_bases[5] = 82;
    dungeon.thing_type_counts[5] = 2;
    test_put_le16(raw, 66, (uint16_t)((1u << 14) | (3u << 10)));
    test_put_le16(raw, 82, 0xffffu);
    test_put_le16(raw, 86, 0xffffu);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        1,
        0,
        1);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall C009 new-object launcher event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x007fu) == 0u,
          "C06 new-object once-only launcher disables the source sensor type");
    CHECK(profile.projectiles.count == 2,
          "C06 new-object launcher creates two CSB runtime projectiles");
    CHECK(profile.projectiles.entries[0].projectileCategory ==
              PROJECTILE_CATEGORY_KINETIC &&
              profile.projectiles.entries[1].projectileCategory ==
                  PROJECTILE_CATEGORY_KINETIC,
          "C06 new-object launcher creates kinetic projectiles");
    CHECK((uint16_t)profile.projectiles.entries[0].reserved1 ==
              (uint16_t)(5u << 10) &&
              (uint16_t)profile.projectiles.entries[1].reserved1 ==
                  (uint16_t)((5u << 10) | 1u),
          "C06 new-object launcher preserves allocated associated things");
    CHECK(test_get_le16(raw, 82) == 0xfffeu &&
              test_get_le16(raw, 84) == 27u &&
              test_get_le16(raw, 86) == 0xfffeu &&
              test_get_le16(raw, 88) == 27u,
          "C06 new-object launcher materializes two arrow weapon records");
    CHECK(profile.projectiles.entries[0].mapX == 2 &&
              profile.projectiles.entries[0].mapY == 0 &&
              profile.projectiles.entries[0].cell == 3 &&
              profile.projectiles.entries[1].cell == 0,
          "C06 new-object launcher starts one square ahead with opposite/next cells");
    CHECK(profile.projectiles.entries[0].kineticEnergy == 6 &&
              profile.projectiles.entries[0].stepEnergy == 8 &&
              profile.projectiles.entries[0].attack == 100,
          "C06 new-object launcher carries kinetic, step, and source attack values");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 2,
          "C06 new-object launcher schedules one C49 movement event per projectile");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        1,
        (uint8_t)(0u << 5),
        (uint16_t)DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_SQUARE_OBJ,
        (uint16_t)(1u << 2),
        (uint16_t)(((7u | (9u << 8)) << 4) | 0xbu));
    dungeon.thing_data_bases[5] = 82;
    dungeon.thing_type_counts[5] = 2;
    test_put_le16(raw, 68, (uint16_t)(5u << 10));
    test_put_le16(raw, 82, (uint16_t)((1u << 14) | (5u << 10) | 1u));
    test_put_le16(raw, 86, 0xfffeu);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        0,
        1,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall C015 square-object launcher event fires on the current tick");
    type_data = (uint16_t)(raw[70] | ((uint16_t)raw[71] << 8));
    CHECK((type_data & 0x007fu) == 0u,
          "C06 square-object once-only launcher disables the source sensor type");
    CHECK(profile.projectiles.count == 2,
          "C06 square-object launcher creates two CSB runtime projectiles");
    CHECK(profile.projectiles.entries[0].projectileCategory ==
              PROJECTILE_CATEGORY_KINETIC &&
              profile.projectiles.entries[0].projectileSubtype ==
                  PROJECTILE_SUBTYPE_KINETIC_ARROW &&
              profile.projectiles.entries[1].projectileCategory ==
                  PROJECTILE_CATEGORY_KINETIC,
          "C06 square-object launcher creates kinetic object projectiles");
    CHECK((uint16_t)profile.projectiles.entries[0].reserved1 ==
              (uint16_t)(5u << 10) &&
              (uint16_t)profile.projectiles.entries[1].reserved1 ==
                  (uint16_t)((1u << 14) | (5u << 10) | 1u),
          "C06 square-object launcher preserves the unlinked associated things");
    CHECK(profile.projectiles.entries[0].mapX == 0 &&
              profile.projectiles.entries[0].mapY == 0 &&
              profile.projectiles.entries[0].cell == 2 &&
              profile.projectiles.entries[1].cell == 3,
          "C06 square-object launcher starts one square ahead with opposite/next cells");
    CHECK(profile.projectiles.entries[0].kineticEnergy == 7 &&
              profile.projectiles.entries[0].stepEnergy == 9 &&
              profile.projectiles.entries[0].attack == 100,
          "C06 square-object launcher carries kinetic, step, and source attack values");
    CHECK(test_get_le16(raw, 68) == 0xfffeu &&
              test_get_le16(raw, 82) == 0xfffeu &&
              test_get_le16(raw, 86) == 0xfffeu,
          "C06 square-object launcher unlinks both objects from the source square chain");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 2,
          "C06 square-object launcher schedules one C49 movement event per object projectile");

    make_real_format_c013_storage_rotation_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    {
        CSB_V1_F0141G0209ObjectInfoReceiptPc34 info;
        int receipt_ok = csb_v1_runtime_f0141_g0209_object_info_receipt_pc34(
            &dungeon, (uint16_t)(5u << 10), &info);
        CHECK(receipt_ok && info.object_info_index == 31 &&
                  dm1_v1_dungeon_get_object_type_for_info_index_pc34(
                      info.object_info_index) == 32,
              "C013 real-format object maps subtype 8 through F0141/G0237 to type 32");
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = 0xffffu;
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C013 wall storage pickup queues one remote square event");
        CHECK(leader_hand == (uint16_t)(5u << 10),
              "C013 wall storage pickup moves matching object into leader hand");
        CHECK(test_get_le16(raw, 66) == (uint16_t)((3u << 10) | 4u) &&
                  test_get_le16(raw, 100) == (uint16_t)(3u << 10) &&
                  test_get_le16(raw, 68) == 0xfffeu,
              "C013 wall storage pickup rotates same-cell sensors after processing");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C013 pickup remote fakewall event fires on the current tick");
        CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) != 0,
              "C013 pickup remote event opens the target fakewall");
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C013 wall storage deposit queues one remote square event");
        CHECK(leader_hand == 0xffffu,
              "C013 wall storage deposit clears leader hand");
        CHECK(test_get_le16(raw, 66) == (uint16_t)(3u << 10) &&
                  test_get_le16(raw, 68) == (uint16_t)((3u << 10) | 4u),
              "C013 wall storage deposit rotates sensors back to the first record");
        CHECK(test_get_le16(raw, 108) == 0xfffeu &&
                  test_get_le16(raw, 100) == (uint16_t)(5u << 10) &&
                  test_get_le16(raw, 68) == (uint16_t)((3u << 10) | 4u),
              "C013 wall storage deposit links the object back into the wall cell");
    }

    make_real_format_c013_storage_rotation_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    test_put_le16(raw, 72, (uint16_t)(DM1_EFFECT_HOLD << 3));
    test_put_le16(raw, 104, (uint16_t)(DM1_EFFECT_HOLD << 3));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = 0xffffu;
        int event_index;
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile, 0, 0, 0, &leader_hand) == 1,
              "C013 HOLD pickup triggers the source remote action");
        event_index = find_last_queued_event_type(&profile, DM1_EVENT_FAKEWALL);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].c_effect ==
                      DM1_EFFECT_CLEAR,
              "C013 HOLD pickup resolves to CLEAR after the hand becomes occupied");
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile, 0, 0, 0, &leader_hand) == 1,
              "C013 HOLD deposit triggers the source remote action");
        event_index = find_last_queued_event_type(&profile, DM1_EVENT_FAKEWALL);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].c_effect ==
                      DM1_EFFECT_SET,
              "C013 HOLD deposit resolves to SET after the hand becomes empty");
    }

    make_real_format_c013_storage_rotation_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.leader_index = 0;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderHandThing = 0xffffu;
    profile.csbwin_gameblock2_summary_valid = 1;
    profile.csbwin_object_in_hand = 0xffffu;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
              &profile,
              0,
              0,
              0) == 1,
          "C013 runtime-hand pickup queues one remote square event");
    CHECK(profile.party_state.LeaderHandThing == (uint16_t)(5u << 10) &&
              profile.csbwin_object_in_hand == profile.party_state.LeaderHandThing,
          "C013 runtime-hand pickup writes the live CSB party hand");
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
              &profile,
              0,
              0,
              0) == 1,
          "C013 runtime-hand deposit queues one remote square event");
    CHECK(profile.party_state.LeaderHandThing == 0xffffu &&
              profile.csbwin_object_in_hand == 0xffffu,
          "C013 runtime-hand deposit clears the live CSB party hand");

    /* F0275 selects C013 pickup/deposit using G0415's real empty-hand
     * state. F0032 may return -1 for an unsupported item subtype, but that
     * does not make a populated hand empty. */
    make_real_format_c013_storage_rotation_dungeon(
        &dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[5] = 2;
    test_put_le16(raw, 112, 0xfffeu);
    test_put_le16(raw, 114, 100u); /* outside the bounded F0032 weapon range */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.party_state.LeaderHandThing = (uint16_t)((5u << 10) | 1u);
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
              &profile, 0, 0, 0) == 0 &&
              profile.party_state.LeaderHandThing ==
                  (uint16_t)((5u << 10) | 1u) &&
              count_queued_event_type(&profile, DM1_EVENT_FAKEWALL) == 0,
          "C013 does not treat an unclassified held object as an empty hand");

    /* MOVESENS.C F0275 C004 consumes a matching hand object, but unlike
     * C011/C017 does not require that its C03 is the final same-cell sensor. */
    make_real_format_sensor_dungeon(
        &dungeon, raw, sizeof(raw), 0, 0, 0,
        (uint16_t)((32u << 7) |
                   DM1_SENSOR_WALL_ORNAMENT_CLICK_WITH_SPECIFIC_OBJECT_REMOVED),
        (uint16_t)(DM1_EFFECT_SET << 3), make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    dungeon.thing_type_counts[3] = 5;
    dungeon.thing_data_bases[5] = 108;
    dungeon.thing_type_counts[5] = 1;
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 4u));
    test_put_le16(raw, 100, 0xfffeu); /* later C03 in the same source cell */
    test_put_le16(raw, 102, (uint16_t)((1u << 7) |
                                       DM1_SENSOR_WALL_ORNAMENT_CLICK));
    test_put_le16(raw, 104, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 106, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 108, 0xfffeu);
    test_put_le16(raw, 110, 8u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.leader_index = 0;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderHandThing = (uint16_t)(5u << 10);
    profile.csbwin_gameblock2_summary_valid = 1;
    profile.csbwin_object_in_hand = (uint16_t)(5u << 10);
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
              &profile, 0, 0, 0) == 1,
          "C004 hand-removal does not inherit C011/C017 final-sensor gate");
    CHECK(profile.party_state.LeaderHandThing == 0xffffu &&
              profile.csbwin_object_in_hand == 0xffffu &&
              test_get_le16(raw, 108) == 0xffffu &&
              test_get_le16(raw, 68) == (uint16_t)((3u << 10) | 4u) &&
              test_get_le16(raw, 100) == 0xfffeu,
          "C004 consumes hand without rotating or unlinking either C03 record");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              (raw[real_format_square_offset(2, 0)] & 0x04u) != 0,
          "C004 publishes its F0272/F0261 fakewall effect");

    make_real_format_c011_rotation_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = (uint16_t)(5u << 10);
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C011 wall click removed-rotate queues one remote square event");
        CHECK(leader_hand == 0xffffu,
              "C011 wall click removed-rotate clears the matching leader hand");
        CHECK(test_get_le16(raw, 66) == (uint16_t)((3u << 10) | 4u) &&
                  test_get_le16(raw, 100) == (uint16_t)(3u << 10) &&
                  test_get_le16(raw, 68) == 0xfffeu,
              "C011 wall click removed-rotate applies same-cell sensor rotation");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C011 remote fakewall event fires on the current tick");
        CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) != 0,
              "C011 remote event opens the target fakewall");
    }

    make_real_format_c012_generator_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = 0xffffu;
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C012 wall object generator queues one remote square event");
        CHECK(leader_hand == (uint16_t)(5u << 10),
              "C012 wall object generator places allocated object in leader hand");
        CHECK(test_get_le16(raw, 76) == 0xfffeu &&
                  test_get_le16(raw, 78) == 27u,
              "C012 wall object generator materializes the bounded F0167 arrow object");
    }

    make_real_format_c016_exchange_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = (uint16_t)((5u << 10) | 1u);
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C016 wall object exchanger queues one remote square event");
        CHECK(leader_hand == (uint16_t)(5u << 10),
              "C016 wall object exchanger moves the old square object into leader hand");
        CHECK(test_get_le16(raw, 68) == (uint16_t)((5u << 10) | 1u) &&
                  test_get_le16(raw, 80) == 0xfffeu,
              "C016 wall object exchanger links the old leader object into the wall square");
    }

    make_real_format_c017_remove_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        uint16_t leader_hand = (uint16_t)(5u << 10);
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(
                  &profile,
                  0,
                  0,
                  0,
                  &leader_hand) == 1,
              "C017 wall click removed-remove-sensor queues one remote square event");
        CHECK(leader_hand == 0xffffu,
              "C017 wall click removed-remove-sensor clears the matching leader hand");
        CHECK(test_get_le16(raw, 76) == 0xfffeu &&
                  test_get_le16(raw, 100) == 0xffffu,
              "C017 wall click removed-remove-sensor unlinks and marks the sensor unused");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "C017 remote fakewall event fires on the current tick");
        CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) != 0,
              "C017 remote event opens the target fakewall");
    }

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        1,
        1,
        (uint8_t)(0u << 5),
        (uint16_t)((2u << 7) |
                   DM1_SENSOR_WALL_DOUBLE_PROJ_LAUNCHER_EXPLOSION),
        (uint16_t)(1u << 2),
        (uint16_t)(((20u | (2u << 8)) << 4) | 0xbu));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_SET,
        1,
        1,
        0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 high-energy launcher event fires on the current tick");
    CHECK(profile.projectiles.count == 2 &&
              count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 2,
          "C06 high-energy launcher creates and queues two projectile moves");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 launcher projectile move events dispatch on the next tick");
    CHECK(profile.projectiles.count == 2,
          "C49 open-square projectile movement keeps live projectiles active");
    CHECK(profile.projectiles.entries[0].cell == 1 &&
              profile.projectiles.entries[1].cell == 0,
          "C49 movement applies the ReDMCSB parity cell step to launcher projectiles");
    CHECK(profile.projectiles.entries[0].kineticEnergy == 18 &&
              profile.projectiles.entries[0].attack == 98 &&
              profile.projectiles.entries[0].firstMoveGraceFlag == 0,
          "C49 movement decrements kinetic/attack energy without first-move grace");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_MOVE_PROJECTILE) == 2,
          "C49 movement requeues live launcher projectiles for the following tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 launcher projectile wall-impact events dispatch on the next tick");
    CHECK(profile.projectiles.count == 0,
          "C49 wall impact despawns launcher projectiles");
    CHECK(profile.explosions.count == 2,
          "C49 wall impact materializes launcher projectile explosions");
    CHECK(profile.explosions.entries[0].explosionType ==
              C002_EXPLOSION_LIGHTNING_BOLT &&
              profile.explosions.entries[1].explosionType ==
              C002_EXPLOSION_LIGHTNING_BOLT,
          "C49 wall impact preserves launcher lightning explosion type");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 2,
          "C49 wall impact schedules C25 explosion advance events");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C25 launcher impact explosion events dispatch on the next tick");
    CHECK(profile.explosions.count == 0,
          "C25 one-shot launcher impact explosions despawn after advance");
    CHECK(count_queued_event_type(&profile, DM1_EVENT_EXPLOSION) == 0,
          "C25 one-shot launcher impact explosions do not requeue");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[5] = 82;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, 0xfffeu);
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 3;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 0;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 10;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 associated-object fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 associated-object fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 associated-object wall-impact event dispatches");
    CHECK(profile.projectiles.count == 0,
          "C49 kinetic wall impact despawns the object projectile");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(5u << 10) &&
              test_get_le16(raw, 82) == 0xfffeu,
          "C49 kinetic wall impact materializes the associated object on the source square");

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        1,
        0,
        (uint8_t)(1u << 5),
        (uint16_t)((51u << 7) | DM1_SENSOR_FLOOR_OBJECT),
        (uint16_t)(DM1_EFFECT_SET << 3),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    dungeon.thing_data_bases[5] = 82;
    dungeon.thing_type_counts[5] = 1;
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 31;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 0;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 10;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 C004 object-sensor fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 C004 object-sensor fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 C004 object-sensor wall-impact event dispatches");
    CHECK(profile.projectiles.count == 0 &&
              test_get_le16(raw, 66) == (uint16_t)(3u << 10) &&
              test_get_le16(raw, 68) == (uint16_t)(5u << 10),
          "C49 C004 object-sensor materializes the object behind the sensor");
    CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) == 0x04u,
          "C49 C004 object-sensor opens the target fakewall in the same tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 C004 advances to the following tick");
    CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) == 0x04u,
          "C49 C004 object-sensor opens the target fakewall");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 72;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[5] = 80;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[real_format_square_offset(2, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(1u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 72, 0xfffeu);
    test_put_le16(raw, 74,
                  (uint16_t)(2u | (0u << 5) | (1u << 10) |
                             (2u << 13)));
    test_put_le16(raw, 76, 0u);
    test_put_le16(raw, 80, 0xfffeu);
    test_put_le16(raw, 82, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 4;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 0;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 10;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 associated-object teleporter fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 associated-object teleporter fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 associated-object teleporter wall-impact event dispatches");
    CHECK(profile.projectiles.count == 0,
          "C49 associated-object teleporter impact despawns the projectile");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(1u << 10) &&
              test_get_le16(raw, 72) == 0xfffeu,
          "C49 associated-object teleporter leaves the C05 thing in place");
    CHECK(test_get_le16(raw, 68) == (uint16_t)(5u << 10) &&
              test_get_le16(raw, 80) == 0xfffeu,
          "C49 associated-object teleporter moves the object to the target square without CM2 cell rotation");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[5] = 82;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 0)] = (uint8_t)(1u << 5);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, 0xffffu);
    test_put_le16(raw, 68, 0xffffu);
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 5;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 0;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 10;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 empty-square drop fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 empty-square drop fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 empty-square wall-impact event dispatches");
    CHECK(profile.projectiles.count == 0,
          "C49 empty-square wall impact despawns the projectile");
    CHECK((raw[real_format_square_offset(1, 0)] & 0x10u) == 0x10u,
          "C49 empty-square drop creates a square thing-list flag");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(5u << 10) &&
              test_get_le16(raw, 68) == 0xffffu,
          "C49 empty-square drop inserts the associated object into the reserved first-thing slot");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[1] = 68;
    dungeon.thing_type_counts[1] = 1;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(1u << 10));
    test_put_le16(raw, 68, 0xfffeu);
    test_put_le16(raw, 70,
                  (uint16_t)(2u | (2u << 5) | (1u << 10) |
                             (2u << 13)));
    test_put_le16(raw, 72, 0u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 6;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 projectile teleporter fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 projectile teleporter fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 projectile teleporter event dispatches");
    CHECK(profile.projectiles.count == 1,
          "C49 projectile teleporter keeps the projectile alive");
    CHECK(profile.projectiles.entries[0].mapX == 2 &&
              profile.projectiles.entries[0].mapY == 2 &&
              profile.projectiles.entries[0].direction == 1 &&
              profile.projectiles.entries[0].cell == 0,
          "C49 projectile teleporter applies target, relative direction, and relative cell rotation");
    {
        int event_index = find_queued_event_type(&profile,
                                                 DM1_EVENT_MOVE_PROJECTILE);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].b_mapX == 2 &&
                  profile.timeline_queue.events[event_index].b_mapY == 2 &&
                  profile.timeline_queue.events[event_index].c_cell == 0,
              "C49 projectile teleporter requeues movement from the teleported state");
    }

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[1] = 70;
    dungeon.thing_type_counts[1] = 2;
    raw[real_format_square_offset(0, 2)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((5u << 5) | 0x10u | 0x08u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)((1u << 10) | 0u));
    test_put_le16(raw, 68, (uint16_t)((1u << 10) | 1u));
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72,
                  (uint16_t)(2u | (2u << 5) | (1u << 10) |
                             (2u << 13)));
    test_put_le16(raw, 74, 0u);
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78,
                  (uint16_t)(0u | (2u << 5) | (1u << 10) |
                             (2u << 13)));
    test_put_le16(raw, 80, 0u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 7;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 chained projectile teleporter fixture creates a kinetic projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 chained projectile teleporter fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 chained projectile teleporter event dispatches");
    CHECK(profile.projectiles.count == 1,
          "C49 chained projectile teleporter keeps the projectile alive");
    CHECK(profile.projectiles.entries[0].mapX == 2 &&
              profile.projectiles.entries[0].mapY == 2 &&
              profile.projectiles.entries[0].direction == 2 &&
              profile.projectiles.entries[0].cell == 1,
          "C49 chained projectile teleporter applies both relative rotations");
    {
        int event_index = find_queued_event_type(&profile,
                                                 DM1_EVENT_MOVE_PROJECTILE);
        CHECK(event_index >= 0 &&
                  profile.timeline_queue.events[event_index].b_mapX == 2 &&
                  profile.timeline_queue.events[event_index].b_mapY == 2 &&
                  profile.timeline_queue.events[event_index].c_cell == 1,
              "C49 chained projectile teleporter requeues from the chain target");
    }

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 82;
    dungeon.thing_type_counts[4] = 1;
    dungeon.thing_data_bases[5] = 98;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(1, 0)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 82, 0xfffeu);
    test_put_le16(raw, 84, 0xfffeu);
    raw[86] = 3u;     /* C03: keeps thrown sharp weapons in G0243. */
    raw[87] = 0xffu;  /* single centered creature. */
    test_put_le16(raw, 88, 500u);
    test_put_le16(raw, 96, 0u);
    test_put_le16(raw, 98, 0xfffeu);
    test_put_le16(raw, 100, 27u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 4;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 0;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(5u << 10);
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 creature-hit fixture creates a kinetic arrow projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 creature-hit fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 creature-hit event dispatches");
    CHECK(profile.projectiles.count == 0,
          "C49 creature hit despawns the object projectile");
    CHECK(test_get_le16(raw, 84) == (uint16_t)(5u << 10) &&
              test_get_le16(raw, 98) == 0xfffeu,
          "C49 kept sharp arrow links into GROUP.Slot");
    CHECK(test_get_le16(raw, 66) == (uint16_t)(4u << 10),
          "C49 kept sharp arrow does not replace the square group chain");
    CHECK(test_get_le16(raw, 88) < 500u,
          "C49 creature hit writes projectile damage into GROUP.Health");
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 2;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_MAGICAL;
        projectile_input.subtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 8;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 3;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 party empty-cell fixture creates a spell projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 party empty-cell fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 party empty-cell event dispatches");
    CHECK(profile.projectiles.count == 1,
          "C49 projectile entering an unoccupied party cell remains live");
    CHECK(profile.projectiles.entries[0].mapX == 0 &&
              profile.projectiles.entries[0].mapY == 1 &&
              profile.projectiles.entries[0].cell == 1,
          "C49 party empty-cell movement commits the cross-cell step");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100,
          "C49 projectile entering an empty party cell does not damage the champion");

    for (int spell_owner = 0; spell_owner < 2; ++spell_owner) {
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    profile.champion_count = 3;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 3;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 0;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 1;
    profile.party_state.Champions[1].CurrentHealth = 100;
    profile.party_state.Champions[1].MaximumHealth = 100;
    profile.party_state.Champions[1].Attributes = 0;
    profile.party_state.Champions[1].Cell = 2;
    profile.party_state.Champions[2].CurrentHealth = 100;
    profile.party_state.Champions[2].MaximumHealth = 100;
    profile.party_state.Champions[2].Attributes = 0;
    profile.party_state.Champions[2].Cell = 1;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x216u;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_MAGICAL;
        projectile_input.subtype = PROJECTILE_SUBTYPE_LIGHTNING_BOLT;
        projectile_input.ownerKind = spell_owner
            ? PROJECTILE_OWNER_CHAMPION : PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = spell_owner ? 1 : 8;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 3;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = 20;
        projectile_input.launcherStrength = 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = 0xff82;
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input,
                  &profile.projectiles,
                  &projectile_slot,
                  &first_move) == 1 &&
                  projectile_slot == 0,
              "C49 party-hit fixture creates a spell projectile");
        queue_projectile_move_event(&profile, &first_move);
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C49 party-hit fixture advances to first move tick");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "first C49 advances the launcher projectile into the party square");
    CHECK(profile.projectiles.count == 1 &&
              profile.projectiles.entries[0].mapX == 0 &&
              profile.projectiles.entries[0].mapY == 1 &&
              profile.projectiles.entries[0].cell == 1 &&
              profile.party_state.Champions[2].CurrentHealth == 100 &&
              profile.csbwin_random_seed == 0x216u,
          "F0219 defers party collision and G0349 draws until the next C49");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second C49 checks the launcher projectile in its current party square");
    CHECK(profile.projectiles.count == 0,
          "C49 party hit consumes the projectile");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 0 &&
              profile.party_state.Champions[1].CurrentHealth < 100 &&
              profile.party_state.Champions[2].CurrentHealth < 100,
          "C49/F0213 skips dead champions and applies launcher damage plus party-square blast to living champions");
    CHECK(profile.party_state.Champions[2].MaximumDamageReceived == 0 &&
              profile.party_state.Champions[2].HideDamageReceivedEventIndex >= 0,
          "C49 damage schedules its HUD hide event without changing the melee indicator");
    CHECK(profile.csbwin_random_seed != 0x216u,
          "C49 launcher/champion C15 hit consumes shared G0349 through F0216");
    }

    for (int weapon_owner = 0; weapon_owner < 4; ++weapon_owner) {
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 82;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    test_put_le16(raw, 82, THING_ENDOFLIST);
    raw[84] = 0u; /* C05 weapon Type 0, resolved through F0158. */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    profile.champion_count = 1;
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 1;
    profile.party_state.LeaderIndex = 0;
    profile.leader_index = 0;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].MaximumHealth = 100;
    profile.party_state.Champions[0].Attributes = 0;
    profile.party_state.Champions[0].Cell = 1;
    profile.party_state.Champions[0].Direction = 3;
    profile.variant_id = CSB_V1_VARIANT_ST_F20E;
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0xC050u;
    {
        struct ProjectileCreateInput_Compat projectile_input;
        struct TimelineEvent_Compat first_move;
        int projectile_slot = -1;
        memset(&projectile_input, 0, sizeof(projectile_input));
        memset(&first_move, 0, sizeof(first_move));
        projectile_input.category = PROJECTILE_CATEGORY_KINETIC;
        projectile_input.subtype = PROJECTILE_SUBTYPE_KINETIC_ARROW;
        projectile_input.ownerKind = PROJECTILE_OWNER_LAUNCHER;
        projectile_input.ownerIndex = 9;
        projectile_input.mapIndex = 0;
        projectile_input.mapX = 1;
        projectile_input.mapY = 1;
        projectile_input.cell = 0;
        projectile_input.direction = 3;
        projectile_input.kineticEnergy = 20;
        projectile_input.attack = weapon_owner == 2 ? 1 : 20;
        projectile_input.launcherStrength = weapon_owner == 2 ? 1 : 20;
        projectile_input.stepEnergy = 1;
        projectile_input.currentTick = (int)profile.game_time;
        projectile_input.associatedThing = (int)(THING_TYPE_WEAPON << 10);
        if (weapon_owner == 1) {
            profile.party_x = 1;
            profile.party_dir = 3;
            CHECK(csb_v1_runtime_spawn_champion_projectile(
                      &profile, 0, 32, PROJECTILE_SUBTYPE_KINETIC_ARROW,
                      PROJECTILE_CATEGORY_KINETIC, 20, 20, COMBAT_ATTACK_NORMAL,
                      1, (uint16_t)(THING_TYPE_WEAPON << 10), 0, 0,
                      &projectile_slot) && projectile_slot == 0 &&
                      profile.projectiles.entries[0].reserved1 ==
                          (THING_TYPE_WEAPON << 10),
                  "F0326 creates the champion's exact C05 projectile");
            profile.party_x = 0;
        } else {
        CHECK(F0810_PROJECTILE_Create_Compat(
                  &projectile_input, &profile.projectiles,
                  &projectile_slot, &first_move) == 1 && projectile_slot == 0,
              "C49 C05 fixture creates a weapon-associated launcher projectile");
        queue_projectile_move_event(&profile, &first_move);
        }
    }
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "first C49 moves the authenticated C05 projectile into the party square");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 100 &&
              profile.csbwin_random_seed == 0xC050u,
          "C05 projectile defers champion collision and F0216 draws until current-square C49");
    if (weapon_owner == 2) profile.party_state.Champions[0].ShieldStrength = 500;
    if (weapon_owner == 3) profile.candidate_champion_ordinal = 1;
    profile.csbwin_party_sleeping = 1;
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "second C49 resolves the authenticated C05 champion hit");
    CHECK(profile.csbwin_party_sleeping == (weapon_owner == 3),
          "F0217 non-normal projectile damage wakes the sleeping party via F0321");
    CHECK(profile.projectiles.count == 0 &&
              (weapon_owner >= 2 ? profile.party_state.Champions[0].CurrentHealth == 100 :
               profile.party_state.Champions[0].CurrentHealth < 100) &&
              profile.csbwin_random_seed != 0xC050u,
          "C05 F0216 applies champion damage and advances shared G0349");
    }

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        0,
        (uint8_t)(0u << 5),
        (uint16_t)DM1_SENSOR_WALL_END_GAME,
        (uint16_t)(3u << 7),
        0);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(
        &profile,
        DM1_EVENT_WALL,
        DM1_EFFECT_CLEAR,
        0,
        0,
        3);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C06 wall C018 endgame event fires on the current tick");
    CHECK(profile.victory == 1,
          "C06 wall C018 marks the CSB runtime as victorious");
    CHECK(profile.game_over == 0,
          "C06 wall C018 victory does not mark party-death game_over");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 0,
          "victorious CSB runtime blocks later V1 ticks");
}

static void seed_two_champion_party(CSB_V1_PartyState *party)
{
    int i;

    csb_v1_character_init_default(party);
    party->ChampionCount = 2;
    party->ImportedFromDM1 = 1;
    party->PartyDirection = CSB_V1_DIR_NORTH;
    party->LeaderIndex = 0;
    for (i = 0; i < party->ChampionCount; i++) {
        CSB_V1_Champion *champion = &party->Champions[i];
        champion->CurrentHealth = (int16_t)(80 + i);
        champion->MaximumHealth = (int16_t)(100 + i);
        champion->Cell = (uint8_t)i;
        champion->Direction = (uint8_t)((i + 2) & 3);
    }
}

static void test_input_forward_c008_party_possession_sensor(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];
    int i;

    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        1,
        (uint8_t)(1u << 5),
        (uint16_t)((32u << 7) | DM1_SENSOR_FLOOR_PARTY_POSSESSION),
        (uint16_t)(DM1_EFFECT_SET << 3),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    dungeon.thing_data_bases[5] = 76;
    dungeon.thing_type_counts[5] = 1;
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78, 8u);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    seed_two_champion_party(&party);
    party.ChampionCount = 1;
    party.PartyDirection = CSB_V1_DIR_SOUTH;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i) {
        party.Champions[0].Slots[i] = 0xffffu;
    }
    party.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] =
        (uint16_t)(5u << 10);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "C008 fixture party with a matching carried object enters CSB runtime");
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues C008 sensor movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "C008 possession-sensor movement command is consumed");
    CHECK(result.movement_step_applied == 1 &&
              profile.party_x == 0 &&
              profile.party_y == 1,
          "C008 fixture applies one southward movement step");
    CHECK(profile.pc34_party_scents.count == 1u &&
              profile.pc34_party_scents.entries[0].mapIndex == 0u &&
              profile.pc34_party_scents.entries[0].mapX == 0u &&
              profile.pc34_party_scents.entries[0].mapY == 1u &&
              profile.pc34_party_scents.entries[0].strength == 24u,
          "successful C008 movement records the source F0317 destination scent");
    CHECK(result.sensor_trigger_count == 1 &&
              result.sensor_last_type == DM1_SENSOR_FLOOR_PARTY_POSSESSION &&
              result.sensor_last_data == 32,
          "C008 party-possession sensor triggers on matching champion slot object");
    CHECK(result.sensor_event_count == 1 &&
              result.sensor_last_event_type == DM1_EVENT_FAKEWALL &&
              result.sensor_last_effect == DM1_EFFECT_SET,
          "C008 queues the target fakewall SET event");
    CHECK(profile.timeline_queue.eventCount == 1,
          "C008 possession trigger owns one queued timeline event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "C008 queued fakewall event fires on the current tick");
    CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) == 0x04u,
          "C008 fakewall target is opened by the queued SET event");
    raw[real_format_square_offset(0, 2)] = (uint8_t)(1u << 5);
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "second C008 forward input queues a scent-strength probe");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
              result.movement_step_applied == 1,
          "second C008 forward movement commits at game time one");
    /* F0276 C008 queries possession on both addition and removal.
     * The carried object remains in the champion's slot on departure. */
    CHECK(result.sensor_trigger_count == 1 &&
          result.sensor_last_type == DM1_SENSOR_FLOOR_PARTY_POSSESSION &&
          result.sensor_last_effect == DM1_EFFECT_SET &&
          result.sensor_event_count == 1,
          "C008 departure rechecks possession and queues SET");
    CHECK(profile.pc34_party_scents.count == 2u &&
              profile.pc34_party_scents.entries[0].mapY == 1u &&
              profile.pc34_party_scents.entries[0].strength == 25u &&
              profile.pc34_party_scents.entries[1].mapY == 2u &&
              profile.pc34_party_scents.entries[1].strength == 0u,
          "F0317 applies the source reverse strength index on successive moves");

    /* Replay one movement with distinct scent locations and strengths.
     * F0317 scans locations forward but accesses strengths in reverse. */
    profile.party_x = 0;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    profile.party_state.PartyMapX = 0;
    profile.party_state.PartyMapY = 1;
    profile.party_state.PartyDirection = CSB_V1_DIR_SOUTH;
    profile.csbwin_last_party_move_time = profile.game_time - 1u;
    profile.pc34_party_scents.count = 2;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){0, 1, 0, 70};
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){0, 0, 0, 9};
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue, (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "F0317 reverse-index replay queues movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
              result.movement_step_applied == 1,
          "F0317 reverse-index replay moves");
    CHECK(profile.pc34_party_scents.count == 3 &&
              profile.pc34_party_scents.entries[0].strength == 70 &&
              profile.pc34_party_scents.entries[1].strength == 10 &&
              profile.pc34_party_scents.entries[2].strength == 0,
          "F0317 indexes strengths in reverse while scanning locations forward");


    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        0,
        1,
        (uint8_t)(1u << 5),
        (uint16_t)((32u << 7) | DM1_SENSOR_FLOOR_PARTY_POSSESSION),
        (uint16_t)(DM1_EFFECT_SET << 3),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    dungeon.thing_data_bases[5] = 76;
    dungeon.thing_type_counts[5] = 1;
    test_put_le16(raw, 76, 0xfffeu);
    test_put_le16(raw, 78, 9u);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    party.Champions[0].Slots[CSB_V1_SLOT_READY_HAND] =
        (uint16_t)(5u << 10);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "C008 negative fixture party enters CSB runtime");
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue,
              (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "PC-34 forward key queues C008 negative sensor movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "C008 negative possession-sensor movement command is consumed");
    CHECK(result.movement_step_applied == 1 &&
              result.sensor_trigger_count == 0 &&
              result.sensor_event_count == 0,
          "C008 does not trigger when carried object type differs");
    CHECK(profile.timeline_queue.eventCount == 0,
          "C008 negative fixture queues no timeline event");
}

static void make_two_level_current_stairs_fixture(
    CSB_V1_RuntimeProfile *profile,
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    make_real_format_square_event_dungeon(dungeon, raw, raw_size);
    dungeon->level_count = 2;
    dungeon->level_widths[1] = 3;
    dungeon->level_heights[1] = 3;
    dungeon->level_offsets[1] = 9;
    raw[dungeon->level_offsets[0] + real_format_square_offset(1, 1)] =
        (uint8_t)(3u << 5);
    raw[dungeon->level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)((3u << 5) | 0x04u);
    /* ReDMCSB DUNGEON.C F0154 needs global map offsets/levels: both maps
     * share the global window at (0,0), map 1 one level below map 0. */
    dungeon->map_levels[0] = 0;
    dungeon->map_levels[1] = 1;

    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_handle = dungeon;
    profile->current_level = 0;
    profile->party_x = 1;
    profile->party_y = 1;
    profile->party_dir = CSB_V1_DIR_NORTH;
}

static void test_csb_f0318_death_drops_slots_in_source_order(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[128];
    CSB_V1_Champion *champion;
    uint16_t first, second, third;

    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 1, 1,
                                    (uint8_t)(1u << 5), 0, 0, 0);
    dungeon.thing_data_bases[10] = 90;
    dungeon.thing_type_counts[10] = 4;
    test_put_le16(raw, 102, THING_NONE); /* free bones allocation */
    /* Existing floor object, plus two separately owned inventory objects. */
    test_put_le16(raw, 66, (uint16_t)((10u << 10) | 2u));
    for (int i = 0; i < 3; ++i) {
        test_put_le16(raw, 90 + i * 4, THING_ENDOFLIST);
        test_put_le16(raw, 92 + i * 4, (uint16_t)(i + 1));
    }
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 2;
    profile.party_x = profile.party_y = 1;
    champion = &profile.party_state.Champions[0];
    memset(champion->Slots, 0xff, sizeof(champion->Slots));
    champion->CurrentHealth = 1;
    champion->Cell = 2;
    champion->Slots[CSB_V1_SLOT_FEET] = (uint16_t)(10u << 10);
    champion->Slots[CSB_V1_SLOT_READY_HAND] = (uint16_t)((10u << 10) | 1u);
    profile.party_state.Champions[1].CurrentHealth = 100;
    profile.champion_pending_damage[0] = 2;
    (void)csb_v1_runtime_tick_v1(&profile);
    first = (uint16_t)csb_v1_dungeon_get_first_thing(&dungeon, 0, 1, 1);
    second = (uint16_t)(raw[98] | (raw[99] << 8));
    third = (uint16_t)(raw[90] | (raw[91] << 8));
    CHECK(champion->CurrentHealth == 0 &&
          champion->Slots[CSB_V1_SLOT_FEET] == THING_NONE &&
          champion->Slots[CSB_V1_SLOT_READY_HAND] == THING_NONE &&
          first == (uint16_t)((10u << 10) | 2u) &&
          second == (uint16_t)((2u << 14) | (10u << 10)) &&
          third == (uint16_t)((2u << 14) | (10u << 10) | 1u),
          "F0318 drops feet before hands after existing floor things");
    CHECK((uint16_t)(raw[94] | (raw[95] << 8)) ==
              (uint16_t)((2u << 14) | (10u << 10) | 3u) &&
          (uint16_t)(raw[104] | (raw[105] << 8)) == (5u | 0x80u) &&
          (uint16_t)(raw[102] | (raw[103] << 8)) == THING_ENDOFLIST,
          "F0319 appends protected champion-zero bones after dropped objects");
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);

    /* A different champion index must survive in the native two-bit field. */
    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 1, 1,
                                    (uint8_t)(1u << 5), 0, 0, 0);
    dungeon.thing_data_bases[10] = 90;
    dungeon.thing_type_counts[10] = 1;
    test_put_le16(raw, 90, THING_NONE);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    profile.party_state_valid = 1;
    profile.champion_count = profile.party_state.ChampionCount = 2;
    profile.party_x = profile.party_y = 1;
    profile.party_state.Champions[0].CurrentHealth = 100;
    champion = &profile.party_state.Champions[1];
    memset(champion->Slots, 0xff, sizeof(champion->Slots));
    champion->CurrentHealth = 1;
    champion->Cell = 3;
    profile.champion_pending_damage[1] = 2;
    (void)csb_v1_runtime_tick_v1(&profile);
    CHECK((uint16_t)(raw[92] | (raw[93] << 8)) == (5u | 0x80u | 0x4000u) &&
          (uint16_t)(raw[68] | (raw[69] << 8)) ==
              (uint16_t)((3u << 14) | (10u << 10)),
          "F0319 encodes champion one and its cell in the bones");
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
}

/* F0366 uses the return from F0321 as the geometry-blocking
 * predicate. MEDIA593 fixes the no-target return in later ports. */
static void test_csb_wall_collision_rejected_damage(void)
{
    const int variants[] = {CSB_V1_VARIANT_AMIGA31_EN,
                            CSB_V1_VARIANT_AMIGA35_EN,
                            CSB_V1_VARIANT_ST20_EN};
    for (unsigned v = 0; v < sizeof(variants) / sizeof(variants[0]); ++v) {
        for (int reason = 0; reason < 4; ++reason) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData dungeon;
            struct Dm1V1InputCommandQueuePc34Compat queue;
            CSB_V1_InputCommandRuntimeResult result;
            uint8_t raw[192];
            int blocked = variants[v] == CSB_V1_VARIANT_ST20_EN;
            if (reason == 3 && blocked) continue;
            make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
            raw[real_format_square_offset(1, 0)] = 0;
            csb_v1_runtime_init(&p, NULL);
            p.dungeon_handle = &dungeon;
            p.variant_id = variants[v];
            p.current_level = 0;
            p.party_x = 1;
            p.party_y = 1;
            p.party_dir = 0;
            p.party_state_valid = 1;
            p.champion_count = p.party_state.ChampionCount = 1;
            p.party_state.Champions[0].CurrentHealth = reason == 2 ? 0 : 100;
            p.party_state.Champions[0].MaximumHealth = 100;
            p.party_state.Champions[0].Cell = 0;
            memset(p.party_state.Champions[0].Slots, 0xff,
                   sizeof(p.party_state.Champions[0].Slots));
            p.csbwin_random_seed_valid = 1;
            p.csbwin_random_seed = 123;
            if (reason == 0) p.candidate_champion_ordinal = 1;
            if (reason == 1) p.victory = 1;
            if (reason == 3) {
                /* F0313 clamps each slot defense to 100. F0321 C2
                 * halves the average and adds ninja skill, which
                 * can make attack 1 round down to zero. */
                p.party_state.Champions[0].ActionDefense = 300;
                p.party_state.Champions[0].SkillExperience[1] = UINT32_MAX;
                p.party_state.Champions[0].SkillExperienceValid = 1;
            }
            DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
            CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                      &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0),
                  "F0366 rejected damage queues movement");
            CHECK(csb_v1_runtime_process_input_queue(&p, &queue, 0, 0, 0, &result) == 1,
                  "F0366 rejected damage dispatches");
            CHECK(result.movement_blocked_by_wall == blocked &&
                      result.movement_step_applied == !blocked &&
                      p.party_y == (blocked ? 1 : 0) &&
                      p.champion_pending_damage[0] == 0,
                  "F0366 uses F0321 rejection return for geometry blocking");
        }
    }
}

static int test_csb_wall_damage_at_vitality(int vitality, unsigned seed, int action_defense, int variant, int edge)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[192];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    raw[real_format_square_offset(1, 0)] = 0;
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.variant_id = variant;
    p.current_level = 0;
    p.party_x = edge ? 0 : 1;
    p.party_y = 1;
    p.party_dir = edge ? 3 : 0;
    p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_state.Champions[0].MaximumHealth = 100;
    p.party_state.Champions[0].Cell = 0;
    p.party_state.Champions[0].ActionDefense = (uint16_t)action_defense;
    memset(p.party_state.Champions[0].Slots, 0xff,
           sizeof(p.party_state.Champions[0].Slots));
    p.party_state.Champions[0].Statistics[CSB_V1_STAT_VIT][CSB_V1_STAT_CUR] =
        (uint16_t)vitality;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = seed;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0),
          "F0366 vitality fixture queues movement");
    CHECK(csb_v1_runtime_process_input_queue(&p, &queue, 0, 0, 0, &result) == 1 &&
              result.movement_blocked_by_wall,
          "F0366 vitality fixture hits a wall");
    CHECK(p.csbwin_random_seed != seed && p.champion_pending_damage[0] > 0,
          "F0366 vitality fixture executes damage");
    CHECK(p.audio_runtime.totalRequests == 1 &&
              p.audio_runtime.lastPlayedSoundIndex == CSB_V1_SOUND_PARTY_DAMAGED,
          "F0366 requests one party-damaged sound for a damaging wall collision");
    return p.champion_pending_damage[0];
}

static void test_csb_blocked_input_variant_policy(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST_F20E,
        CSB_V1_VARIANT_AMIGA31_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    for (unsigned int i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CSB_V1_DungeonData dungeon;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        CSB_V1_InputCommandRuntimeResult result;
        uint8_t raw[192];
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        raw[real_format_square_offset(1, 0)] = 0;
        csb_v1_runtime_init(&p, NULL);
        p.dungeon_handle = &dungeon;
        p.variant_id = variants[i];
        p.current_level = 0;
        p.party_x = p.party_y = 1;
        p.party_dir = 0;
        p.party_state_valid = 1;
        p.champion_count = p.party_state.ChampionCount = 1;
        p.party_state.Champions[0].CurrentHealth = 100;
        p.party_state.Champions[0].MaximumHealth = 100;
        DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
        queue.count = 4;
        queue.commands[0].command = DM1_V1_COMMAND_MOVE_FORWARD;
        queue.commands[1].command = DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
        queue.commands[2].command = DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
        queue.commands[3].command = DM1_V1_COMMAND_TURN_RIGHT;
        CHECK(csb_v1_runtime_process_input_queue(&p, &queue, 0, 0, 0, &result) == 1 &&
                  result.movement_blocked_by_wall,
              "F0366 blocked movement reaches F0357");
        CHECK(queue.count == (i < 2 ? 0u : i == 3 ? 2u : 1u) &&
                  (i < 2 || queue.commands[0].command == DM1_V1_COMMAND_RELEASE_CHAMPION_ICON) &&
                  (i != 3 || queue.commands[1].command == DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL),
              "F0357 retains only source-variant release commands after blocked movement");
    }
}

static void test_csb_f0313_zero_vitality(void)
{
    /* F0313 uses the same modulus for 0 and 7. F0366 targets two
     * wound slots and turns their defenses into pending damage. */
    unsigned seed = 8u * 0x9e3779b9u;
    int zero = test_csb_wall_damage_at_vitality(0, seed, 5, CSB_V1_VARIANT_AMIGA35_EN, 0);
    int seven = test_csb_wall_damage_at_vitality(7, seed, 5, CSB_V1_VARIANT_ST20_EN, 0);
    CHECK(test_csb_wall_damage_at_vitality(0, seed, 5, CSB_V1_VARIANT_AMIGA35_EN, 1) == 2,
          "F0151 out-of-map wall applies F0366 collision damage");
    CHECK(zero == 2 && seven == 2,
          "F0313 zero vitality uses the source defense modulus");
}

static void test_input_current_stairs_turn_and_back_take_stairs(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];

    /* ReDMCSB CLIKMENU.C F0365 lines 164-168 routes turns on a
     * current stairs square to F0364_COMMAND_TakeStairs instead of
     * rotation. F0366 lines 264-266 applies the same rule to MOVE_BACKWARD.
     */
    make_two_level_current_stairs_fixture(
        &profile, &dungeon, raw, sizeof(raw));
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue,
              DM1_V1_COMMAND_TURN_RIGHT,
              0,
              0) == 1,
          "current-stairs fixture queues TURN_RIGHT");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "TURN_RIGHT on current stairs is consumed");
    CHECK(result.stair_transition_applied == 1 &&
              result.deferred_new_party_map_index_valid == 1 &&
              result.deferred_new_party_map_index == 1,
          "TURN_RIGHT on current stairs applies the deferred stairs transition");
    CHECK(profile.current_level == 1 &&
              result.old_party_level == 0 &&
              result.new_party_level == 1,
          "TURN_RIGHT on current stairs moves from level 0 to level 1");
    CHECK(result.movement_step_applied == 0 &&
              result.runtime_state_changed == 1,
          "TURN_RIGHT on current stairs does not claim an ordinary movement step");
    CHECK(result.movement_timing_applied == 0,
          "turning on stairs leaves the movement gates unchanged");

    make_two_level_current_stairs_fixture(
        &profile, &dungeon, raw, sizeof(raw));
    profile.party_state_valid = 1;
    profile.champion_count = 2;
    profile.party_state.ChampionCount = 2;
    profile.party_state.Champions[0].CurrentHealth = 100;
    profile.party_state.Champions[0].CurrentStamina = 100;
    profile.party_state.Champions[0].MaximumStamina = 100;
    profile.party_state.Champions[1].CurrentHealth = 0;
    profile.party_state.Champions[1].CurrentStamina = 100;
    profile.party_state.Champions[1].MaximumStamina = 100;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue,
              DM1_V1_COMMAND_MOVE_BACKWARD,
              0,
              0) == 1,
          "current-stairs fixture queues MOVE_BACKWARD");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "MOVE_BACKWARD on current stairs is consumed");
    CHECK(result.stair_transition_applied == 1 &&
              result.movement_step_attempted == 1 &&
              result.movement_step_applied == 0,
          "MOVE_BACKWARD on current stairs uses TakeStairs instead of bounded step");
    CHECK(profile.current_level == 1 &&
              profile.party_x == 1 &&
              profile.party_y == 1 &&
              result.disabled_movement_ticks_after == 0 &&
              result.movement_timing_applied == 0,
          "MOVE_BACKWARD on current stairs lands without ordinary movement timing");
    CHECK(profile.party_state.Champions[0].CurrentStamina == 99 &&
              profile.party_state.Champions[1].CurrentStamina == 100,
          "F0366 charges only living champions before taking stairs");
    CHECK(profile.pc34_party_scents.count == 0u &&
              profile.csbwin_last_party_move_time == 0u,
          "F0364 stair removal does not add a destination scent");
}

/* F0276 C005 uses the wrong variable in MEDIA176 until the
 * MEDIA346 fix. The older case jumps past even inverted/HOLD effects. */
static void test_csb_stairs_sensor_source_versions(void)
{
    const int variants[] = {CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST_F20E,
                            CSB_V1_VARIANT_ST_F20J, CSB_V1_VARIANT_ST21_EN,
                            CSB_V1_VARIANT_AMIGA31_EN};
    for (unsigned i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        for (int invert = 0; invert < 2; ++invert) {
            CSB_V1_RuntimeProfile p;
            CSB_V1_DungeonData dungeon;
            CSB_V1_PartyState party;
            struct Dm1V1InputCommandQueuePc34Compat queue;
            CSB_V1_InputCommandRuntimeResult result;
            uint8_t raw[128];
            make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw),
                1, 0, (uint8_t)(3u << 5), DM1_SENSOR_FLOOR_PARTY_ON_STAIRS,
                (uint16_t)((DM1_EFFECT_HOLD << 3) | (invert << 5)),
                make_sensor_target(2, 0, 0));
            raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[i];
            p.dungeon_handle = &dungeon;
            seed_two_champion_party(&party);
            party.ChampionCount = 1;
            party.PartyMapX = party.PartyMapY = 1;
            party.PartyDirection = CSB_V1_DIR_NORTH;
            CHECK(csb_v1_runtime_set_party_state(&p, &party) == 0,
                  "C005 source-version fixture imports party");
            p.party_x = p.party_y = 1;
            p.party_dir = CSB_V1_DIR_NORTH;
            DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
            CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                      &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) == 1 &&
                  csb_v1_runtime_process_input_queue(&p, &queue, 0, 0, 0, &result) == 1,
                  "C005 source-version fixture enters stairs");
            CHECK((result.sensor_trigger_count > 0) == (i >= 3),
                  "C005 stairs sensor skips all effects before MEDIA346");
            p.dungeon_handle = NULL;
            csb_v1_runtime_cleanup(&p);
        }
    }
}

/* MOVESENS.C F0276 C009: the comparison is compiled per edition.
 * ReDMCSB notes this sensor is absent from original dungeons. */
static void test_floor_version_checker_edition_thresholds(void)
{
    static const struct {
        CSB_V1_VariantId variant;
        int maximum;
    } cases[] = {
        { CSB_V1_VARIANT_ST20_EN, 20 },
        { CSB_V1_VARIANT_ST21_EN, 21 },
        { CSB_V1_VARIANT_ST_F20E, 20 },
        { CSB_V1_VARIANT_ST_F20J, 20 },
        { CSB_V1_VARIANT_REFERENCE_I34_EN, 34 },
        { CSB_V1_VARIANT_AMIGA31_EN, 31 },
        { CSB_V1_VARIANT_AMIGA35_EN, 35 },
        { CSB_V1_VARIANT_FMTOWNS_EN, 31 },
    };
    size_t i;
    for (i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        int offset;
        for (offset = 0; offset <= 1; ++offset) {
            CSB_V1_RuntimeProfile profile;
            CSB_V1_DungeonData dungeon;
            CSB_V1_PartyState party;
            struct Dm1V1InputCommandQueuePc34Compat queue;
            CSB_V1_InputCommandRuntimeResult result;
            uint8_t raw[128];
            make_real_format_sensor_dungeon(
                &dungeon, raw, sizeof(raw), 1, 1, (uint8_t)(1u << 5),
                9u, (uint16_t)(DM1_EFFECT_SET << 3),
                make_sensor_target(2, 0, 0));
            test_put_le16(raw, 70, (uint16_t)(((cases[i].maximum + offset) << 7) | 9u));
            raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
            csb_v1_runtime_init(&profile, NULL);
            profile.variant_id = cases[i].variant;
            profile.dungeon_handle = &dungeon;
            seed_two_champion_party(&party);
            party.ChampionCount = 1;
            party.PartyMapX = 1;
            party.PartyMapY = 2;
            party.PartyDirection = CSB_V1_DIR_NORTH;
            CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
                  "version checker imports party");
            profile.party_x = 1;
            profile.party_y = 2;
            profile.party_dir = CSB_V1_DIR_NORTH;
            DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
            CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
                      &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) == 1,
                  "version checker queues forward");
            CHECK(csb_v1_runtime_process_input_queue(
                      &profile, &queue, 0, 0, 0, &result) == 1,
                  "version checker processes forward");
            CHECK(result.sensor_trigger_count == (offset == 0 ? 1 : 0),
                  "C009 compares against its compiled edition version");
        }
    }
}

static void test_input_floor_sensor_leave_before_enter(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];

    /* F0267 removes the source before adding the destination. Both HOLD
     * sensors address the same fakewall, so the final receipt must be SET. */
    make_real_format_sensor_dungeon(
        &dungeon, raw, sizeof(raw), 1, 0, (uint8_t)(1u << 5),
        DM1_SENSOR_FLOOR_PARTY, (uint16_t)(DM1_EFFECT_HOLD << 3),
        make_sensor_target(2, 0, 0));
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[3] = 70;
    dungeon.thing_type_counts[3] = 2;
    /* Move the two square-first entries ahead of the sensor records. */
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 1u));
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, DM1_SENSOR_FLOOR_PARTY);
    test_put_le16(raw, 74, (uint16_t)(DM1_EFFECT_HOLD << 3));
    test_put_le16(raw, 76, make_sensor_target(2, 0, 0));
    test_put_le16(raw, 78, 0xfffeu);
    test_put_le16(raw, 80, DM1_SENSOR_FLOOR_PARTY);
    test_put_le16(raw, 82, (uint16_t)(DM1_EFFECT_HOLD << 3));
    test_put_le16(raw, 84, make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    seed_two_champion_party(&party);
    party.ChampionCount = 1;
    party.PartyDirection = CSB_V1_DIR_NORTH;
    party.PartyMapX = party.PartyMapY = 1;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "leave/enter sensor fixture imports party");
    profile.party_x = profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_MOVE_FORWARD, 0, 0) == 1,
          "leave/enter sensor fixture queues forward");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "leave/enter sensor fixture processes forward");
    CHECK(result.sensor_trigger_count == 2 &&
              result.sensor_last_effect == DM1_EFFECT_SET,
          "source HOLD clears before destination HOLD sets");
}

static void test_input_turn_nondirectional_hold_sensor(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];

    /* F0365 calls F0276 with PartySquare=true on both sides of
     * the turn. F0276 skips non-directional C003 before HOLD handling. */
    make_real_format_sensor_dungeon(
        &dungeon, raw, sizeof(raw), 1, 1, (uint8_t)(1u << 5),
        DM1_SENSOR_FLOOR_PARTY, (uint16_t)(DM1_EFFECT_HOLD << 3),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    seed_two_champion_party(&party);
    party.ChampionCount = 1;
    party.PartyMapX = party.PartyMapY = 1;
    party.PartyDirection = CSB_V1_DIR_NORTH;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "turn HOLD fixture imports party");
    profile.party_x = profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue, DM1_V1_COMMAND_TURN_RIGHT, 0, 0) == 1,
          "turn HOLD fixture queues right");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "turn HOLD fixture processes right");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST &&
              result.sensor_trigger_count == 0 && result.sensor_event_count == 0,
          "F0276 skips non-directional C003 while turning in place");
}

static void test_input_turn_directional_floor_sensor(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];

    /* ReDMCSB CLIKMENU.C F0365 lines 169-172 runs F0276 before and
     * after F0284 rotates the party.  A C003 directional floor sensor
     * therefore triggers on the post-turn direction, not the old one.
     */
    make_real_format_sensor_dungeon(
        &dungeon,
        raw,
        sizeof(raw),
        1,
        1,
        (uint8_t)(1u << 5),
        (uint16_t)((2u << 7) | DM1_SENSOR_FLOOR_PARTY),
        (uint16_t)(DM1_EFFECT_SET << 3),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);

    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;
    seed_two_champion_party(&party);
    party.ChampionCount = 1;
    party.PartyDirection = CSB_V1_DIR_NORTH;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "directional turn-sensor fixture party enters CSB runtime");
    profile.party_x = 1;
    profile.party_y = 1;
    profile.party_dir = CSB_V1_DIR_NORTH;

    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueCommandPc34Compat(
              &queue,
              DM1_V1_COMMAND_TURN_RIGHT,
              0,
              0) == 1,
          "directional turn-sensor fixture queues TURN_RIGHT");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1,
          "TURN_RIGHT on directional floor sensor is consumed");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST &&
              result.sensor_source_remove_checked == 1 &&
              result.sensor_destination_add_checked == 1,
          "TURN_RIGHT runs removal before rotation and addition after rotation");
    CHECK(result.sensor_trigger_count == 1 &&
              result.sensor_last_type == DM1_SENSOR_FLOOR_PARTY &&
              result.sensor_last_data == 2 &&
              result.sensor_last_effect == DM1_EFFECT_SET,
          "directional C003 floor sensor triggers on the new EAST direction");
    CHECK(result.sensor_event_count == 1 &&
              result.sensor_last_event_type == DM1_EVENT_FAKEWALL,
          "directional C003 turn sensor queues the target fakewall event");
    CHECK(profile.timeline_queue.eventCount == 1,
          "directional C003 turn sensor owns one queued timeline event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "directional C003 queued fakewall event fires on the current tick");
    CHECK((raw[real_format_square_offset(2, 0)] & 0x04u) == 0x04u,
          "directional C003 fakewall target is opened by the queued SET event");
}

static void test_input_command_queue_turn_reaches_runtime_party_state(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_PartyState after;
    struct Dm1V1InputQueueProcessResultPc34Compat dispatch;

    /* This is a focused CSB V1 command-boundary gate, not a full
     * movement/playability claim.  ReDMCSB COMMAND.C F0380 lines
     * 2075-2127 dequeues one source command and lines 2150-2156
     * dispatch C001/C002 turns to CLIKMENU.C F0365; F0365 lines
     * 156-173 maps TURN_RIGHT to party_dir+1 and calls CHAMPION.C F0284
     * lines 117-130 to rotate champion Cell/Direction. */
    csb_v1_runtime_init(&profile, NULL);
    seed_two_champion_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "runtime accepts a seeded imported party for input binding");

    CHECK(csb_v1_runtime_enqueue_input_command(
              &profile, DM1_V1_COMMAND_TURN_RIGHT, 291, 125) == 1,
          "CSB runtime queues one source TURN_RIGHT command");
    CHECK(profile.input_command_queue.count == 1U,
          "input command queue contains one queued command before dispatch");
    CHECK(csb_v1_runtime_process_one_input_command(&profile, 0, 0, 0) == 1,
          "CSB runtime processes one queued input command");
    CHECK(csb_v1_runtime_get_last_input_dispatch(&profile, &dispatch) == 1,
          "last input dispatch reports one dequeued command");
    CHECK(dispatch.command == DM1_V1_COMMAND_TURN_RIGHT,
          "last input dispatch preserves the TURN_RIGHT source command id");
    CHECK(dispatch.dispatchedTurn == 1 && dispatch.dispatchedMove == 0,
          "queue boundary classifies TURN_RIGHT as a turn dispatch");
    CHECK(profile.input_dispatch_count == 1U,
          "CSB runtime records the command dispatch count");
    CHECK(profile.input_command_queue.count == 0U,
          "input command queue is empty after the turn dispatch");
    CHECK(profile.party_dir == CSB_V1_DIR_EAST,
          "queued TURN_RIGHT reaches CSB runtime party_dir NORTH->EAST");
    CHECK(csb_v1_runtime_get_party_state(&profile, &after) == 2,
          "runtime party snapshot remains visible after queued turn");
    CHECK(after.PartyDirection == CSB_V1_DIR_EAST,
          "party snapshot direction follows the queued turn");
    CHECK(after.Champions[0].Cell == 1 &&
              after.Champions[1].Cell == 2,
          "queued turn rotates champion cells by +1 mod 4");
    CHECK(after.Champions[0].Direction == 3 &&
              after.Champions[1].Direction == 0,
          "queued turn rotates champion directions by +1 mod 4");
}

static void test_input_command_queue_move_boundary_does_not_claim_movement(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[64];
    size_t i;
    struct Dm1V1InputQueueProcessResultPc34Compat dispatch;

    csb_v1_runtime_init(&profile, NULL);
    seed_two_champion_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "runtime accepts a seeded imported party for move-boundary guard");
    /* The bounded open-step probe fail-closes without a source-authoritative
     * dungeon, so the boundary fixture supplies a real-format open-corridor
     * map covering the default (5,5) start pose. */
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.level_widths[0] = 8;
    dungeon.level_heights[0] = 8;
    for (i = 0; i < sizeof(raw); ++i) {
        raw[i] = (uint8_t)(1u << 5); /* C01_ELEMENT_CORRIDOR */
    }
    profile.dungeon_handle = &dungeon;
    profile.current_level = 0;
    CHECK(csb_v1_runtime_enqueue_input_command(
              &profile, DM1_V1_COMMAND_MOVE_FORWARD, 263, 125) == 1,
          "CSB runtime queues one source MOVE_FORWARD command");
    CHECK(csb_v1_runtime_process_one_input_command(&profile, 0, 0, 0) == 1,
          "CSB runtime dequeues one MOVE_FORWARD command at the command boundary");
    CHECK(csb_v1_runtime_get_last_input_dispatch(&profile, &dispatch) == 1,
          "last input dispatch reports MOVE_FORWARD was dequeued");
    CHECK(dispatch.command == DM1_V1_COMMAND_MOVE_FORWARD &&
              dispatch.dispatchedMove == 1,
          "queue boundary classifies MOVE_FORWARD as a move dispatch");
    CHECK(profile.party_dir == CSB_V1_DIR_NORTH,
          "MOVE_FORWARD boundary does not mutate party_dir before CSB movement is bound");
    CHECK(profile.party_x == CSB_V1_START_PARTY_X &&
              profile.party_y == CSB_V1_START_PARTY_Y - 1,
          "MOVE_FORWARD boundary reaches the bounded open-step runtime movement");
}

static void test_csbwin_gameblock2_summary_applies_runtime_handoff(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    CSB_V1_CSBWin512BodyReport summary;

    csb_v1_runtime_init(&profile, NULL);
    seed_two_champion_party(&party);
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "runtime accepts seeded party before CSBWin summary handoff");

    memset(&summary, 0, sizeof(summary));
    summary.header_valid = 1;
    summary.sections_verified = CSB_V1_CSBWIN_512_SECTION_COUNT;
    summary.game_time = 123456u;
    summary.random_seed = 0xA1B2C3D4u;
    summary.object_in_hand = 0x4321u;
    summary.num_character = 2u;
    summary.party_x = 12u;
    summary.party_y = 7u;
    summary.party_facing = 3u;
    summary.party_level = 4u;
    summary.hand_char = 1u;
    summary.magic_caster = 0u;
    /* CSBWin SaveGame.cpp:1791-1792/1845/1852 restores a fixed MaxTimer
     * slot pool plus a NumTimer-owned active TimerQueue prefix.  The
     * decoded summaries cover the whole pool, so this fixture keeps
     * num_timer == timer_queue_summary_count == 3 active entries inside a
     * max_timers == timer_summary_count == 3 pool; the decoder also stamps
     * every timer with its pool source_index (cc57e9aca contract). */
    summary.num_timer = 3u;
    summary.first_avail_timer = 2u;
    summary.max_timers = 3u;
    summary.item16_queue_len = 5u;
    summary.max_item16 = 6u;
    summary.timer_sequence = 0x2468u;
    summary.last_monster_attack_time = 0x01020304u;
    summary.last_party_move_time = 0x11121314u;
    summary.party_move_disable_timer = 8u;
    summary.word11712 = 0x55u;
    summary.word11714 = 0x66u;
    summary.champions[0].valid = 1;
    strcpy(summary.champions[0].name, "TIGGY");
    strcpy(summary.champions[0].title, "APPRENTICE");
    summary.champions[0].facing = 2u;
    summary.champions[0].char_position = 3u;
    summary.champions[0].word24 = 0x2468;
    summary.champions[0].byte30 = 0x30u;
    summary.champions[0].byte31 = 0x31u;
    summary.champions[0].attack_type = 5;
    summary.champions[0].byte33 = 0x33;
    summary.champions[0].incantation[0] = 96;
    summary.champions[0].incantation[1] = 102;
    summary.champions[0].incantation[2] = 108;
    summary.champions[0].incantation[3] = 114;
    summary.champions[0].facing3 = 1u;
    summary.champions[0].max_recent_damage = 23u;
    summary.champions[0].poison_count = 4u;
    summary.champions[0].ubyte43 = 0x43u;
    summary.champions[0].busy_timer = -16;
    summary.champions[0].timer_index = 17;
    summary.champions[0].char_flags = 0x1234;
    summary.champions[0].wounds = 0x00A5;
    summary.champions[0].hp = 321;
    summary.champions[0].max_hp = 456;
    summary.champions[0].stamina = 1234;
    summary.champions[0].max_stamina = 2345;
    summary.champions[0].mana = 67;
    summary.champions[0].max_mana = 89;
    summary.champions[0].food = 1500;
    summary.champions[0].water = 1600;
    summary.champions[0].word64 = -7;
    summary.champions[0].load = 777u;
    summary.champions[0].attributes[0][0] = 90u;
    summary.champions[0].attributes[0][1] = 50u;
    summary.champions[0].attributes[0][2] = 10u;
    summary.champions[0].attributes[1][0] = 91u;
    summary.champions[0].attributes[1][1] = 51u;
    summary.champions[0].attributes[1][2] = 11u;
    summary.champions[0].attributes[2][0] = 92u;
    summary.champions[0].attributes[2][1] = 52u;
    summary.champions[0].attributes[2][2] = 12u;
    summary.champions[0].attributes[3][0] = 93u;
    summary.champions[0].attributes[3][1] = 53u;
    summary.champions[0].attributes[3][2] = 13u;
    summary.champions[0].attributes[4][0] = 94u;
    summary.champions[0].attributes[4][1] = 54u;
    summary.champions[0].attributes[4][2] = 14u;
    summary.champions[0].attributes[5][0] = 95u;
    summary.champions[0].attributes[5][1] = 55u;
    summary.champions[0].attributes[5][2] = 15u;
    summary.champions[0].attributes[6][0] = 96u;
    summary.champions[0].attributes[6][1] = 56u;
    summary.champions[0].attributes[6][2] = 16u;
    summary.champions[0].skill_experience[0] = 2000u;
    summary.champions[0].skill_experience[7] = 8000u;
    summary.champions[0].skill_temp_adjust[7] = 1000;
    summary.champions[0].shield_strength = 88u;
    summary.champions[0].talents = 0xCAFEBABEu;
    summary.champions[0].fingerprint = 0xBEEFu;
    summary.champions[0].cause_of_damage = 0x0042u;
    summary.champions[0].monster_causing_damage = 0x0055u;
    summary.champions[0].portrait[0] = 0xA0u;
    summary.champions[0].portrait[463] = 0xA1u;
    summary.champions[0].possessions[0] = 0x2200u;
    summary.champions[0].possessions[1] = 0x2201u;
    summary.champions[1].valid = 1;
    strcpy(summary.champions[1].name, "BORIS");
    strcpy(summary.champions[1].title, "WIZARD");
    summary.champions[1].hp = 111;
    summary.champions[1].max_hp = 222;
    summary.character_tail_brightness = 0x0123;
    summary.character_tail_see_thru_walls = 1u;
    summary.character_tail_magic_footprints_active = 1u;
    summary.character_tail_party_shield = 0x0022;
    summary.character_tail_fire_shield = 0x0033;
    summary.character_tail_spell_shield = 0x0044;
    summary.character_tail_num_footprint_entries = 24u;
    summary.character_tail_freeze_life_timer = 6u;
    summary.character_tail_first_magic_footprint = 7u;
    summary.character_tail_last_magic_footprint = 8u;
    summary.character_tail_party_footprints[0] = 0x4000u;
    summary.character_tail_party_footprints[23] = 0x4017u;
    summary.character_tail_byte13220[0] = 0x90u;
    summary.character_tail_byte13220[23] = 0xA7u;
    summary.character_tail_invisible = 1u;
    summary.item16_summary_total = 3u;
    summary.item16_summary_count = 3u;
    summary.item16[0].valid = 1;
    summary.item16[0].monster_index = 0x1234u;
    summary.item16[0].facings = 0x20u;
    summary.item16[0].positions = 0x21u;
    summary.item16[0].ubyte4 = 0x22u;
    summary.item16[0].ubyte5 = 0x23u;
    summary.item16[0].target_x = 0x24u;
    summary.item16[0].target_y = 0x25u;
    summary.item16[0].previous_x = 0x26u;
    summary.item16[0].previous_y = 0x27u;
    summary.item16[0].current_x = 0x28u;
    summary.item16[0].current_y = 0x29u;
    summary.item16[0].single_monster_status[0] = 0x2Au;
    summary.item16[0].single_monster_status[3] = 0x2Du;
    summary.item16[1].valid = 1;
    summary.item16[1].monster_index = 0x5678u;
    summary.item16[1].facings = 0x30u;
    summary.item16[1].positions = 0x31u;
    summary.item16[1].target_x = 0x32u;
    summary.item16[1].target_y = 0x33u;
    summary.item16[2].valid = 1;
    summary.item16[2].monster_index = 0xffffu;
    summary.item16[2].facings = 0x44u;
    summary.timer_summary_total = 3u;
    summary.timer_summary_count = 3u;
    summary.timers[0].valid = 1;
    summary.timers[0].source_index = 0u;
    summary.timers[0].time = 0x01020304u;
    summary.timers[0].function = 70u;
    summary.timers[0].ubyte5 = 0xA5u;
    summary.timers[0].ubyte6 = 0x06u;
    summary.timers[0].sequence = 0x2222u;
    summary.timers[0].level = 5u;
    summary.timers[1].valid = 1;
    summary.timers[1].source_index = 1u;
    summary.timers[1].time = 0x11121314u;
    summary.timers[1].function = DM1_EVENT_FIRESHIELD;
    summary.timers[1].ubyte5 = 0x03u;
    summary.timers[1].ubyte6 = 0x33u;
    summary.timers[1].sequence = 0x3333u;
    summary.timers[1].level = 6u;
    summary.timers[2].valid = 1;
    summary.timers[2].source_index = 2u;
    summary.timers[2].function = 49u;
    summary.timers[2].sequence = 0x4444u;
    summary.timer_queue_summary_total = 3u;
    summary.timer_queue_summary_count = 3u;
    summary.timer_queue[0] = 2u;
    summary.timer_queue[1] = 0u;
    summary.timer_queue[2] = 1u;

    CHECK(csb_v1_runtime_apply_csbwin_gameblock2_summary(
              &profile, &summary) == 0,
          "CSBWin GAMEBLOCK2 summary applies to runtime profile");
    CHECK(profile.game_time == 123456u &&
              profile.timeline_queue.gameTick == 123456u,
          "CSBWin summary updates game_time and timeline queue tick");
    CHECK(profile.party_x == 12 && profile.party_y == 7 &&
              profile.party_z == 4 && profile.current_level == 4 &&
              profile.party_dir == 3,
          "CSBWin summary updates party pose and current level");
    CHECK(csb_v1_dungeon_get_current_level() == 4,
          "CSBWin summary publishes current level to dungeon singleton");
    CHECK(profile.champion_count == 2 &&
              profile.leader_index == 1 &&
              profile.magic_caster_index == 0,
          "CSBWin summary updates champion count, leader, and caster indexes");
    CHECK(profile.party_state.ChampionCount == 2 &&
              profile.party_state.PartyDirection == 3 &&
              profile.party_state.LeaderIndex == 1 &&
              profile.party_state.MagicCasterIndex == 0,
          "CSBWin summary keeps existing party snapshot metadata aligned");
    CHECK(profile.csbwin_gameblock2_summary_valid == 1 &&
              profile.csbwin_random_seed == 0xA1B2C3D4u &&
              profile.csbwin_object_in_hand == 0x4321u &&
              profile.party_state.LeaderHandThing == 0x4321u,
          "CSBWin summary stores RNG seed and cursor object in runtime hand state");
    CHECK(profile.csbwin_num_timer == 3u &&
              profile.csbwin_first_avail_timer == 2u &&
              profile.csbwin_max_timers == 3u &&
              profile.csbwin_timer_sequence == 0x2468u,
          "CSBWin summary stores timer metadata for later timer-body import");
    CHECK(profile.csbwin_item16_queue_len == 5u &&
              profile.csbwin_max_item16 == 6u,
          "CSBWin summary stores ITEM16 queue/capacity metadata");
    CHECK(profile.csbwin_last_monster_attack_time == 0x01020304u &&
              profile.csbwin_last_party_move_time == 0x11121314u &&
              profile.csbwin_party_move_disable_timer == 8u,
          "CSBWin summary stores action timestamps and movement cooldown");
    CHECK(csb_v1_runtime_apply_csbwin_champion_summaries(
              &profile, &summary) == 0,
          "CSBWin decoded CHARDESC summaries apply to runtime party state");
    CHECK(profile.party_state_valid == 1 &&
              profile.party_state.ChampionCount == 2,
          "CSBWin champion handoff creates a two-champion party snapshot");
    CHECK(strcmp(profile.party_state.Champions[0].Name, "TIGGY") == 0 &&
              strcmp(profile.party_state.Champions[0].Title,
                     "APPRENTICE") == 0,
          "CSBWin champion handoff copies fixed-width identity text");
    CHECK(profile.party_state.Champions[0].CurrentHealth == 321 &&
              profile.party_state.Champions[0].MaximumHealth == 456 &&
              profile.party_state.Champions[0].CurrentStamina == 1234 &&
              profile.party_state.Champions[0].MaximumStamina == 2345 &&
              profile.party_state.Champions[0].CurrentMana == 67 &&
              profile.party_state.Champions[0].MaximumMana == 89,
          "CSBWin champion handoff copies vitals");
    CHECK(profile.party_state.Champions[0].Statistics[CSB_V1_STAT_STR]
                                                 [CSB_V1_STAT_MIN] == 11u &&
              profile.party_state.Champions[0].Statistics[CSB_V1_STAT_STR]
                                                     [CSB_V1_STAT_CUR] == 51u &&
              profile.party_state.Champions[0].Statistics[CSB_V1_STAT_STR]
                                                     [CSB_V1_STAT_MAX] == 91u &&
              profile.party_state.Champions[0].Statistics[CSB_V1_STAT_LUCK]
                                                     [CSB_V1_STAT_MIN] == 10u,
          "CSBWin champion handoff maps ATTRIBUTE max/current/min into Firestaff stats");
    CHECK(profile.party_state.Champions[0].SkillExperienceValid == 1u &&
              profile.party_state.Champions[0].SkillExperience[7] == 8000u &&
              profile.party_state.Champions[0].SkillTemporaryExperience[7] == 1000 &&
              /* This summary fixture has opaque RN slots, not resolved
               * dungeon objects. Query XP explicitly without modifiers. */
              csb_v1_runtime_get_champion_skill_level(&profile, 0, 0x4007) == 5 &&
              profile.party_state.Champions[0].Skills[7] == 5u,
          "CSBWin champion handoff preserves full skill XP and derives F0303 levels");
    CHECK(profile.party_state.Champions[0].Slots[0] == 0x2200u &&
              profile.party_state.Champions[0].Slots[1] == 0x2201u,
          "CSBWin champion handoff copies possession RN slots");
    CHECK(profile.party_state.Champions[0].Portrait[0] == 0xA0u &&
              profile.party_state.Champions[0].Portrait[463] == 0xA1u &&
              profile.party_state.Champions[0].Portrait[464] == 0u,
          "CSBWin champion handoff copies CHARDESC portrait bytes into runtime portrait");
    CHECK(profile.party_state.Champions[0].Cell == 3u &&
              profile.party_state.Champions[0].Direction == 2u &&
              profile.party_state.Champions[0].ActionIndex == 5u &&
              profile.party_state.Champions[0].EnableActionEventIndex == -16 &&
              profile.party_state.Champions[0].HideDamageReceivedEventIndex == 17,
          "CSBWin champion handoff copies pose and action timer state");
    CHECK(profile.party_state.Champions[0].CsbWinWord24 == 0x2468 &&
              profile.party_state.Champions[0].CsbWinByte30 == 0x30u &&
              profile.party_state.Champions[0].CsbWinByte31 == 0x31u &&
              profile.party_state.Champions[0].Incantation[0] == 96 &&
              profile.party_state.Champions[0].Incantation[3] == 114 &&
              profile.party_state.Champions[0].CsbWinByte33 == 0x33 &&
              profile.party_state.Champions[0].CsbWinFacing3 == 1u &&
              profile.party_state.Champions[0].CsbWinUByte43 == 0x43u,
          "CSBWin champion handoff preserves CHARDESC action/body bytes");
    CHECK(profile.party_state.Champions[0].Attributes == 0x1234u &&
              profile.party_state.Champions[0].Wounds == 0x00A5u &&
              profile.party_state.Champions[0].PoisonEventCount == 4u &&
              profile.party_state.Champions[0].Food == 1500 &&
              profile.party_state.Champions[0].Water == 1600 &&
              profile.party_state.Champions[0].Load == 777u &&
              profile.party_state.Champions[0].ShieldStrength == 88u &&
              profile.party_state.Champions[0].Talents == 0xCAFEBABEu &&
              profile.party_state.Champions[0].Fingerprint == 0xBEEFu &&
              profile.party_state.Champions[0].CauseOfDamage == 0x0042u &&
              profile.party_state.Champions[0].MonsterCausingDamage == 0x0055u &&
              profile.party_state.Champions[0].ActionDefense == (uint16_t)-7 &&
              profile.party_state.Champions[0].CsbWinWord64 == -7,
          "CSBWin champion handoff copies status, food, water, load, and body metadata");
    CHECK(strcmp(profile.party_state.Champions[1].Name, "BORIS") == 0 &&
              profile.party_state.Champions[1].CurrentHealth == 111 &&
              profile.party_state.Champions[1].MaximumHealth == 222,
          "CSBWin champion handoff copies the second active champion");
    profile.party_z = 1;
    profile.current_level = 6;
    {
        CSB_V1_CSBWin512BodyReport exported;
        profile.party_state.Champions[0].ActionDefense = (uint16_t)-14;
        memset(&exported, 0, sizeof(exported));
        CHECK(csb_v1_runtime_export_csbwin_champion_summaries(
                  &profile, &exported) == 2,
              "CSBWin champion export writes active CHARDESC summaries");
        CHECK(exported.header_valid == 1 &&
                  exported.sections_verified ==
                      CSB_V1_CSBWIN_512_SECTION_COUNT &&
                  exported.num_character == 2u &&
                  exported.party_x == 12u &&
                  exported.party_y == 7u &&
                  exported.party_level == 6u &&
                  exported.party_facing == 3u &&
                  exported.hand_char == 1u &&
                  exported.magic_caster == 0u &&
                  exported.object_in_hand == 0x4321u,
              "CSBWin champion export writes GAMEBLOCK2 party metadata from current runtime level");
        CHECK(exported.champions[0].valid == 1 &&
                  strcmp(exported.champions[0].name, "TIGGY") == 0 &&
                  strcmp(exported.champions[0].title, "APPRENTICE") == 0 &&
                  exported.champions[0].hp == 321 &&
                  exported.champions[0].max_hp == 456 &&
                  exported.champions[0].stamina == 1234 &&
                  exported.champions[0].max_stamina == 2345 &&
                  exported.champions[0].mana == 67 &&
                  exported.champions[0].max_mana == 89,
              "CSBWin champion export preserves identity and vitals");
        CHECK(exported.champions[0].attributes[1][0] == 91u &&
                  exported.champions[0].attributes[1][1] == 51u &&
                  exported.champions[0].attributes[1][2] == 11u &&
                  exported.champions[0].attributes[0][0] == 90u &&
                  exported.champions[0].attributes[0][1] == 50u &&
                  exported.champions[0].attributes[0][2] == 10u,
              "CSBWin champion export maps Firestaff stats back to ATTRIBUTE max/current/min");
        CHECK(exported.champions[0].skill_experience[7] == 8000u &&
                  exported.champions[0].skill_temp_adjust[7] == 1000,
              "CSBWin champion export preserves imported full skill XP state");
        CHECK(exported.champions[0].possessions[0] == 0x2200u &&
                  exported.champions[0].possessions[1] == 0x2201u &&
                  exported.champions[0].portrait[0] == 0xA0u &&
                  exported.champions[0].portrait[463] == 0xA1u,
              "CSBWin champion export preserves slots and portrait bytes");
        CHECK(exported.champions[0].word24 == 0x2468 &&
                  exported.champions[0].facing == 2u &&
                  exported.champions[0].char_position == 3u &&
                  exported.champions[0].byte30 == 0x30u &&
                  exported.champions[0].byte31 == 0x31u &&
                  exported.champions[0].attack_type == 5 &&
                  exported.champions[0].byte33 == 0x33 &&
                  exported.champions[0].incantation[0] == 96 &&
                  exported.champions[0].incantation[3] == 114 &&
                  exported.champions[0].facing3 == 1u &&
                  exported.champions[0].max_recent_damage == 23u &&
                  exported.champions[0].poison_count == 4u &&
                  exported.champions[0].ubyte43 == 0x43u &&
                  exported.champions[0].busy_timer == -16 &&
                  exported.champions[0].timer_index == 17,
              "CSBWin champion export preserves action/body/timer bytes");
        CHECK(exported.champions[0].char_flags == 0x1234 &&
                  exported.champions[0].wounds == 0x00A5 &&
                  exported.champions[0].food == 1500 &&
                  exported.champions[0].water == 1600 &&
                  exported.champions[0].load == 777u &&
                  exported.champions[0].shield_strength == 88u &&
                  exported.champions[0].talents == 0xCAFEBABEu &&
                  exported.champions[0].fingerprint == 0xBEEFu &&
                  exported.champions[0].cause_of_damage == 0x0042u &&
                  exported.champions[0].monster_causing_damage == 0x0055u &&
                  exported.champions[0].word64 == -14,
              "CSBWin champion export preserves status and body metadata");
        CHECK(exported.champions[2].valid == 0 &&
                  exported.champions[3].valid == 0,
              "CSBWin champion export clears inactive CHARDESC slots");
    }
    CHECK(csb_v1_runtime_apply_csbwin_body_runtime_summaries(
              &profile, &summary) == 0,
          "CSBWin decoded body summaries apply to runtime preservation fields");
    CHECK(profile.csbwin_body_runtime_summary_valid == 1 &&
              profile.csbwin_character_tail_brightness == 0x0123 &&
              profile.csbwin_character_tail_party_shield == 0x0022 &&
              profile.csbwin_character_tail_fire_shield == 0x0033 &&
              profile.csbwin_character_tail_spell_shield == 0x0044 &&
              profile.csbwin_character_tail_freeze_life_timer == 6u &&
              profile.csbwin_character_tail_invisible == 1u,
          "CSBWin runtime summary stores character-tail spell state");
    CHECK(profile.pc34_party_scents.count == 24u &&
              profile.pc34_party_scents.firstScentIndex == 7u &&
              profile.pc34_party_scents.lastScentIndex == 8u &&
              profile.pc34_party_scents.entries[0].mapIndex == 16u &&
              profile.pc34_party_scents.entries[23].mapX == 23u &&
              profile.pc34_party_scents.entries[23].strength == 0xa7u,
          "CSBWin footprint words materialize the live scent list");
    CHECK(profile.csbwin_character_tail_party_footprints[0] == 0x4000u &&
              profile.csbwin_character_tail_party_footprints[23] == 0x4017u &&
              profile.csbwin_character_tail_byte13220[0] == 0x90u &&
              profile.csbwin_character_tail_byte13220[23] == 0xA7u,
          "CSBWin runtime summary stores footprint history bytes");
    CHECK(profile.csbwin_item16_summary_total == 3u &&
              profile.csbwin_item16_summary_count == 3u &&
              profile.csbwin_item16[0].monster_index == 0x1234u &&
              profile.csbwin_item16[0].target_x == 0x24u &&
              profile.csbwin_item16[1].monster_index == 0x5678u,
          "CSBWin runtime summary stores bounded ITEM16 active-monster records");
    CHECK(csb_v1_runtime_materialize_csbwin_item16_summaries(&profile) == 2,
          "CSBWin ITEM16 summaries materialize active monster records");
    CHECK(profile.csbwin_runtime_item16_count == 2u &&
              profile.csbwin_runtime_item16_total == 3u,
          "CSBWin ITEM16 materialization skips unused negative word0 slots");
    CHECK(profile.csbwin_runtime_item16[0].valid == 1 &&
              profile.csbwin_runtime_item16[0].monster_index == 0x1234u &&
              profile.csbwin_runtime_item16[0].facings == 0x20u &&
              profile.csbwin_runtime_item16[0].positions == 0x21u &&
              profile.csbwin_runtime_item16[0].last_move_time_lsb == 0x22u &&
              profile.csbwin_runtime_item16[0].delay_or_flee_timer == 0x23u &&
              profile.csbwin_runtime_item16[0].target_x == 0x24u &&
              profile.csbwin_runtime_item16[0].target_y == 0x25u &&
              profile.csbwin_runtime_item16[0].previous_x == 0x26u &&
              profile.csbwin_runtime_item16[0].previous_y == 0x27u &&
              profile.csbwin_runtime_item16[0].current_x == 0x28u &&
              profile.csbwin_runtime_item16[0].current_y == 0x29u &&
              profile.csbwin_runtime_item16[0].single_monster_status[0] == 0x2Au &&
              profile.csbwin_runtime_item16[0].single_monster_status[3] == 0x2Du,
          "CSBWin ITEM16 materialization preserves active-monster state bytes");
    CHECK(profile.csbwin_runtime_item16[1].monster_index == 0x5678u &&
              profile.csbwin_runtime_item16[1].facings == 0x30u &&
              profile.csbwin_runtime_item16[1].positions == 0x31u &&
              profile.csbwin_runtime_item16[1].target_x == 0x32u &&
              profile.csbwin_runtime_item16[1].target_y == 0x33u,
          "CSBWin ITEM16 materialization preserves the second active record");
    CHECK(profile.csbwin_timer_summary_total == 3u &&
              profile.csbwin_timer_summary_count == 3u &&
              profile.csbwin_timers[0].time == 0x01020304u &&
              profile.csbwin_timers[0].function == 70u &&
              profile.csbwin_timers[0].sequence == 0x2222u &&
              profile.csbwin_timers[2].function == 49u,
          "CSBWin runtime summary stores bounded timer records");
    CHECK(profile.csbwin_timer_queue_summary_total == 3u &&
              profile.csbwin_timer_queue_summary_count == 3u &&
              profile.csbwin_timer_queue[0] == 2u &&
              profile.csbwin_timer_queue[2] == 1u,
          "CSBWin runtime summary stores timer queue order");
    CHECK(csb_v1_runtime_materialize_csbwin_timer_queue(&profile) == 3,
          "CSBWin timer queue materializes into Firestaff timeline events");
    CHECK(profile.timeline_queue.eventCount == 3,
          "CSBWin materialized timer queue creates three active events");
    {
        int found_light = 0;
        int found_projectile = 0;
        int ti;
        for (ti = 0; ti < profile.timeline_queue.eventCount; ++ti) {
            const struct DM1_Event_V1 *event =
                &profile.timeline_queue.events[profile.timeline_queue.timeline[ti]];
            if (event->type == DM1_EVENT_LIGHT &&
                event->map_time == 0x01020304u &&
                event->priority == 0xA5u &&
                event->b_mapX == 0x06u &&
                event->b_mapY == 0x00u) {
                found_light = 1;
            }
            if (event->type == DM1_EVENT_MOVE_PROJECTILE &&
                event->priority == 0u &&
                event->map_time == 0u) {
                found_projectile = 1;
            }
        }
        CHECK(found_light == 1,
              "CSBWin materialized timers preserve m_time/function/priority/coordinates");
        CHECK(found_projectile == 1,
              "CSBWin materialized timers preserve queued zero-field projectile timer");
    }
    {
        CSB_V1_RuntimeProfile resume_profile;
        csb_v1_runtime_init(&resume_profile, NULL);
        CHECK(csb_v1_runtime_apply_csbwin_resume_report(
                  &resume_profile, &summary) == 0,
              "CSBWin resume report applies the complete runtime handoff");
        CHECK(resume_profile.game_time == 123456u &&
                  resume_profile.party_x == 12 &&
                  resume_profile.party_y == 7 &&
                  resume_profile.current_level == 4 &&
                  resume_profile.party_dir == 3 &&
                  resume_profile.party_state_valid == 1 &&
                  resume_profile.party_state.ChampionCount == 2,
              "CSBWin resume report applies GAMEBLOCK2 and champion state");
        CHECK(csb_v1_dungeon_get_current_level() == 4,
              "CSBWin resume report keeps dungeon singleton on resumed level");
        CHECK(resume_profile.csbwin_runtime_item16_count == 2u &&
                  resume_profile.csbwin_runtime_item16[0].monster_index == 0x1234u,
              "CSBWin resume report materializes ITEM16 active-monster state");
        CHECK(resume_profile.timeline_queue.eventCount == 3,
              "CSBWin resume report materializes the timer queue");
    }

    {
        CSB_V1_RuntimeProfile rejected_profile;
        CSB_V1_RuntimeProfile snapshot;

        csb_v1_runtime_init(&rejected_profile, NULL);
        rejected_profile.game_time = 77u;
        rejected_profile.party_x = 3;
        rejected_profile.party_y = 4;
        rejected_profile.current_level = 2;
        csb_v1_dungeon_set_current_level(2);
        snapshot = rejected_profile;
        summary.timer_queue[0] = summary.timer_summary_count;
        CHECK(csb_v1_runtime_apply_csbwin_resume_report(
                  &rejected_profile, &summary) == -1,
              "CSBWin resume report rejects an out-of-range timer queue reference");
        CHECK(memcmp(&rejected_profile, &snapshot, sizeof(snapshot)) == 0,
              "CSBWin rejected timer queue leaves the live runtime profile unchanged");
        CHECK(csb_v1_dungeon_get_current_level() == 2,
              "CSBWin rejected timer queue restores the shared dungeon level");
        summary.timer_queue[0] = 2u;
    }

    summary.party_facing = 4u;
    {
        CSB_V1_RuntimeProfile rejected_profile;
        csb_v1_runtime_init(&rejected_profile, NULL);
        CHECK(csb_v1_runtime_apply_csbwin_resume_report(
                  &rejected_profile, &summary) == -1,
              "CSBWin resume report rejects out-of-range party direction before handoff");
        CHECK(rejected_profile.csbwin_gameblock2_summary_valid == 0 &&
                  rejected_profile.party_state_valid == 0 &&
                  rejected_profile.timeline_queue.eventCount == 0,
              "CSBWin resume report invalid prevalidation leaves runtime unmodified");
    }
    CHECK(csb_v1_runtime_apply_csbwin_champion_summaries(
              &profile, &summary) == -1,
          "CSBWin champion handoff rejects out-of-range party direction");
    CHECK(csb_v1_runtime_apply_csbwin_gameblock2_summary(
              &profile, &summary) == -1,
          "CSBWin summary rejects out-of-range party direction");
    summary.party_facing = 0u;
    summary.num_character = 5u;
    CHECK(csb_v1_runtime_apply_csbwin_gameblock2_summary(
              &profile, &summary) == -1,
          "CSBWin summary rejects out-of-range champion count");
    summary.num_character = 2u;
    summary.item16_summary_count =
        (uint16_t)(CSB_V1_CSBWIN_MAX_ITEM16_SUMMARIES + 1u);
    CHECK(csb_v1_runtime_apply_csbwin_body_runtime_summaries(
              &profile, &summary) == -1,
          "CSBWin body summary handoff rejects out-of-range bounded list counts");
}

static void test_csbwin_item16_claims_live_ai_ownership(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    int event_index;
    const struct DM1_Event_V1 *event;

    printf("\n-- CSBWin ITEM16 live AI ownership claim --\n");

    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 66;
    dungeon.square_first_thing_count = 1;
    dungeon.thing_data_bases[4] = 70;
    dungeon.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 60 + 0 * 2, 0);
    test_put_le16(raw, 60 + 1 * 2, 0);
    test_put_le16(raw, 60 + 2 * 2, 1);
    test_put_le16(raw, 66, (uint16_t)(4u << 10));
    test_put_le16(raw, 70, 0xfffeu);
    test_put_le16(raw, 72, 0u);
    raw[74] = 9u;
    raw[75] = 0xffu;
    test_put_le16(raw, 76, 40u);
    test_put_le16(raw, 78, 0u);
    test_put_le16(raw, 80, 0u);
    test_put_le16(raw, 82, 0u);
    test_put_le16(raw, 84, 0u);

    csb_v1_runtime_init(&profile, NULL);
    profile.game_time = 100u;
    profile.timeline_queue.gameTick = 100u;
    profile.dungeon_handle = &dungeon;
    profile.csbwin_body_runtime_summary_valid = 1;
    profile.csbwin_item16_summary_count = 1u;
    profile.csbwin_item16_summary_total = 1u;
    profile.csbwin_item16[0].valid = 1;
    profile.csbwin_item16[0].monster_index = (uint16_t)(4u << 10);
    profile.csbwin_item16[0].current_x = 1u;
    profile.csbwin_item16[0].current_y = 1u;
    CHECK(csb_v1_runtime_materialize_csbwin_item16_summaries(&profile) == 1,
          "CSBWin ITEM16 live-AI fixture materializes one active monster");
    CHECK(csb_v1_runtime_claim_csbwin_item16_ai_ownership(&profile) == 1,
          "CSBWin ITEM16 active monster claims live AI ownership");
    CHECK(profile.csbwin_runtime_item16[0].live_ai_owned == 1 &&
              profile.csbwin_runtime_item16[0].live_ai_group_thing ==
                  (uint16_t)(4u << 10) &&
              profile.csbwin_runtime_item16[0].live_ai_map_index == 0 &&
              profile.csbwin_runtime_item16[0].live_ai_map_x == 1 &&
              profile.csbwin_runtime_item16[0].live_ai_map_y == 1,
          "CSBWin ITEM16 claim records the located C04 group square");
    CHECK(profile.csbwin_runtime_item16[0].live_ai_c37_queued == 1 &&
              count_queued_c37_at(&profile, 0, 1, 1) == 1,
          "CSBWin ITEM16 claim schedules a live C37 owner tick");
    event_index = find_queued_event_type(&profile,
                                         DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    event = event_index >= 0 ? &profile.timeline_queue.events[event_index] : NULL;
    CHECK(event && DM1_MAP_TIME_TIME(event->map_time) == 101u &&
              event->priority == (uint8_t)(255u - 21u),
          "CSBWin ITEM16 C37 uses game_time+1 and creature movement priority");
    CHECK(csb_v1_runtime_claim_csbwin_item16_ai_ownership(&profile) == 0 &&
              count_queued_c37_at(&profile, 0, 1, 1) == 1,
          "CSBWin ITEM16 ownership claim is idempotent");
}

static void test_csb_f0407_closed_door_actions(void)
{
    static const int actions[] = {
        DM1_ACTION_CHOP, DM1_ACTION_KICK, DM1_ACTION_SWING,
        DM1_ACTION_HACK, DM1_ACTION_BERZERK, DM1_ACTION_BASH
    };
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeMeleeActionResult result;
    uint8_t raw[128];
    size_t i;

    printf("\n-- CSB F0407 closed-door actions --\n");
    for (i = 0; i < sizeof(actions) / sizeof(actions[0]); ++i) {
        uint8_t group_raw[160];
        make_c38_giggler_steal_fixture(&profile, &dungeon, group_raw, sizeof(group_raw), 100u);
        group_raw[87] = 0u;
        profile.party_dir = 0;
        profile.party_state.Champions[0].Direction = 0;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 1u;
        profile.active_group_state_count = 1u;
        profile.active_group_state[0].valid = 1;
        profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
        profile.active_group_state[0].map_index = 0;
        profile.active_group_state[0].map_x = 1;
        profile.active_group_state[0].map_y = 1;
        profile.active_group_state[0].cells = 0u;
        profile.active_group_state[0].directions = 0u;
        CHECK(csb_v1_runtime_perform_melee_action(&profile, 0, actions[i], &result) &&
                  result.hit_group && !result.hit_door,
              "F0407 falls through to F0402 against a creature");

        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.square_first_thing_base = 66;
        dungeon.square_first_thing_count = 1;
        dungeon.thing_data_bases[0] = 70;
        dungeon.thing_type_counts[0] = 1;
        dungeon.map_door_set0[0] = 1; /* Wooden door, defense 42. */
        raw[real_format_square_offset(1, 1)] = (4u << 5) | 0x10u | 4u;
        test_put_le16(raw, 60, 0u);
        test_put_le16(raw, 62, 0u);
        test_put_le16(raw, 64, 1u); /* Column 2 starts after the one list. */
        test_put_le16(raw, 66, 0u); /* C00 door */
        test_put_le16(raw, 70, 0xfffeu);
        test_put_le16(raw, 72, 0x0100u); /* MeleeDestructible, type 0. */

        csb_v1_runtime_init(&profile, NULL);
        profile.dungeon_handle = &dungeon;
        profile.current_level = 0;
        profile.party_x = 1;
        profile.party_y = 2;
        profile.party_dir = 0;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.party_state.Champions[0].CurrentHealth = 100;
        profile.party_state.Champions[0].MaximumHealth = 100;
        profile.party_state.Champions[0].Direction = 0;
        profile.party_state.Champions[0].CurrentStamina = 1000;
        profile.party_state.Champions[0].MaximumStamina = 1000;
        profile.party_state.Champions[0].Statistics[CSB_V1_STAT_STR][CSB_V1_STAT_CUR] = 160;
        for (int slot = 0; slot < CSB_V1_SLOT_COUNT; ++slot)
            profile.party_state.Champions[0].Slots[slot] = 0xffffu;
        profile.csbwin_random_seed_valid = 1;
        profile.csbwin_random_seed = 1u;

        CHECK(csb_v1_runtime_perform_melee_action(&profile, 0, actions[i], &result) &&
                  result.performed && result.hit_door && result.door_event_scheduled &&
                  count_queued_event_type(&profile, DM1_EVENT_DOOR_DESTRUCTION) == 1,
              "F0407 door action schedules C02 for a destructible wooden door");
        CHECK((raw[real_format_square_offset(1, 1)] & 7u) == 4u,
              "F0232 leaves the door closed during the action");
        CHECK(csb_v1_runtime_tick_v1(&profile) && csb_v1_runtime_tick_v1(&profile) &&
                  (raw[real_format_square_offset(1, 1)] & 7u) == 4u,
              "F0232 keeps the door closed through the first two tick boundaries");
        CHECK(csb_v1_runtime_tick_v1(&profile) &&
                  (raw[real_format_square_offset(1, 1)] & 7u) == 5u,
              "C02 destroys the door at GameTime plus two");
    }
    raw[real_format_square_offset(1, 1)] = (4u << 5) | 0x10u | 4u;
    test_put_le16(raw, 72, 0u); /* Not melee-destructible. */
    CHECK(csb_v1_runtime_perform_melee_action(&profile, 0, DM1_ACTION_CHOP, &result) &&
              result.hit_door && !result.door_event_scheduled &&
              count_queued_event_type(&profile, DM1_EVENT_DOOR_DESTRUCTION) == 0,
          "F0232 rejects a non-destructible door");
    test_put_le16(raw, 72, 0x0100u);
    dungeon.map_door_set0[0] = 0; /* Portcullis defense 110 exceeds F0312 cap. */
    CHECK(csb_v1_runtime_perform_melee_action(&profile, 0, DM1_ACTION_CHOP, &result) &&
              result.hit_door && !result.door_event_scheduled &&
              count_queued_event_type(&profile, DM1_EVENT_DOOR_DESTRUCTION) == 0,
          "F0232 rejects a door whose defense exceeds melee strength");
    raw[real_format_square_offset(1, 1)] = (4u << 5) | 0x10u | 3u;
    CHECK(csb_v1_runtime_perform_melee_action(&profile, 0, DM1_ACTION_CHOP, &result) &&
              !result.hit_door && !result.door_event_scheduled,
          "F0407 falls through to melee when the door is not fully closed");
}

static void test_csb_f0402_facing_and_action_skill(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeMeleeActionResult result;
    CSB_V1_Champion original;
    uint8_t raw[160];
    uint32_t seed;
    int i, critical_difference = 0;

    make_c38_giggler_steal_fixture(&profile, &dungeon, raw, sizeof(raw), 200u);
    raw[87] = 0u;
    test_put_le16(raw, 96u, 0x0226u);
    test_put_le16(raw, 90u, 43u);
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = 0x5ca1ab1eu;
    profile.party_dir = 0;
    profile.party_state.ChampionCount = profile.champion_count = 2;
    profile.party_state.Champions[0].Cell = 2;
    profile.party_state.Champions[0].Direction = 0;
    profile.party_state.Champions[1].Cell = 1;
    profile.party_state.Champions[1].CurrentHealth = 100;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].cells = 0x0cu;
    CHECK(csb_v1_runtime_perform_melee_action(
              &profile, 0, DM1_ACTION_PUNCH, &result) && !result.performed,
          "F0402 blocks a back-row champion with a living ally ahead");
    profile.party_state.Champions[1].CurrentHealth = 0;
    CHECK(csb_v1_runtime_perform_melee_action(
              &profile, 0, DM1_ACTION_PUNCH, &result) && result.performed,
          "F0402 permits the back-row attack when the front cell is empty");
    profile.party_state.Champions[0].Direction = 2;
    CHECK(csb_v1_runtime_perform_melee_action(
              &profile, 0, DM1_ACTION_PUNCH, &result) && !result.performed &&
              result.target_map_x == 1 && result.target_map_y == 3,
          "F0402 targets champion direction even when party direction differs");

    profile.party_state.ChampionCount = profile.champion_count = 1;
    profile.party_state.Champions[0].Cell = 0;
    profile.party_state.Champions[0].Direction = 0;
    profile.party_state.Champions[0].SkillExperienceValid = 1;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        profile.party_state.Champions[0].Slots[i] = THING_NONE;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 60;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 60;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 60;
    }
    memset(profile.party_state.Champions[0].SkillExperience, 0,
           sizeof(profile.party_state.Champions[0].SkillExperience));
    memset(profile.party_state.Champions[0].SkillTemporaryExperience, 0,
           sizeof(profile.party_state.Champions[0].SkillTemporaryExperience));
    original = profile.party_state.Champions[0];
    for (seed = 1u; seed < 8192u && !critical_difference; ++seed) {
        int low_damage, high_damage;
        profile.party_state.Champions[0] = original;
        profile.champion_pending_damage[0] = 0;
        profile.csbwin_random_seed = seed;
        test_put_le16(raw, 90u, 1000u);
        test_put_le16(raw, 88u, 1000u);
        if (!csb_v1_runtime_perform_melee_action(
                &profile, 0, DM1_ACTION_PUNCH, &result)) break;
        low_damage = result.damage;
        profile.party_state.Champions[0] = original;
        /* PUNCH uses C09 FIGHT, with C01 NINJA as its base;
         * C04 and C00 remain unchanged. */
        profile.party_state.Champions[0].SkillExperience[9] = 8000u;
        profile.party_state.Champions[0].SkillExperience[1] = 8000u;
        profile.champion_pending_damage[0] = 0;
        profile.csbwin_random_seed = seed;
        test_put_le16(raw, 90u, 1000u);
        test_put_le16(raw, 88u, 1000u);
        if (!csb_v1_runtime_perform_melee_action(
                &profile, 0, DM1_ACTION_PUNCH, &result)) break;
        high_damage = result.damage;
        critical_difference = low_damage > 0 && high_damage > low_damage;
    }
    CHECK(critical_difference,
          "F0231 critical roll uses PUNCH's G0496 FIGHT skill rather than SWING");
}

static void test_csb_melee_action_returns_native_hp_receipt(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeMeleeActionResult result;
    uint8_t raw[160];
    const uint32_t initial_random_seed = UINT32_C(0x5ca1ab1e);
    uint32_t expected_random_seed = initial_random_seed;
    int i;

    printf("\n-- CSB player melee source HP receipt --\n");
    make_c38_giggler_steal_fixture(&profile, &dungeon, raw, sizeof(raw), 100u);
    /* Two live C04 creatures occupy cells 0 and 3. From the party's southern
     * approach, ReDMCSB F0229 prioritizes target cell 3, so slot 1 is struck
     * even though the champion's own cell is 0. */
    raw[87] = 0u; /* C04 points to ACTIVE_GROUP slot zero on party map. */
    test_put_le16(raw, 90u, 43u);
    test_put_le16(raw, 96u, 0x0226u); /* Group.Count == 1: two creatures. */
    profile.csbwin_random_seed_valid = 1;
    profile.csbwin_random_seed = initial_random_seed;
    profile.party_x = 1;
    profile.party_y = 2;
    profile.party_dir = 0;
    profile.active_group_state_count = 1u;
    profile.active_group_state[0].valid = 1;
    profile.active_group_state[0].group_thing = (uint16_t)(4u << 10);
    profile.active_group_state[0].map_index = 0;
    profile.active_group_state[0].map_x = 1;
    profile.active_group_state[0].map_y = 1;
    profile.active_group_state[0].cells = 0x0cu;
    profile.active_group_state[0].directions = 0u;
    profile.party_state.Champions[0].Cell = 0;
    profile.party_state.Champions[0].SkillExperienceValid = 1;
    profile.csbwin_last_monster_attack_time = 90u;
    for (i = 0; i < CSB_V1_SLOT_COUNT; ++i)
        profile.party_state.Champions[0].Slots[i] = 0xffffu;
    for (i = 0; i < CSB_V1_STAT_COUNT; ++i) {
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MIN] = 60;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_CUR] = 60;
        profile.party_state.Champions[0].Statistics[i][CSB_V1_STAT_MAX] = 60;
    }
    memset(&result, 0, sizeof(result));
    CHECK(csb_v1_runtime_perform_melee_action(
              &profile, 0, DM1_ACTION_PUNCH, &result) == 1,
          "CSB melee action reaches the runtime owner");
    /* F0229 selects an ordered melee target without RNG. F0231 resolves its
     * hit gate before calling F0312 for strength, then uses the shared BASE.C
     * F0027/G0349 stream for damage. */
    for (i = 0; i < 16; ++i) {
        expected_random_seed =
            expected_random_seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    }
    CHECK(expected_random_seed == UINT32_C(0x13220a2e) &&
              profile.csbwin_random_seed == expected_random_seed &&
              result.damage == 1 && result.creature_hp_after == 42,
          "CSB F0231 resolves the hit gate before F0312 and preserves its 16-draw G0349 stream including F0325");
    CHECK(profile.party_state.Champions[0].SkillExperience[9] == 2u &&
              profile.party_state.Champions[0].SkillExperience[1] == 2u &&
              profile.champion_pending_damage[0] == 3u,
          "F0231 hit awards source skill XP before six stamina and queues underflow");
    CHECK(result.performed && result.action_index == DM1_ACTION_PUNCH &&
              result.target_map_index == 0 && result.target_map_x == 1 &&
              result.target_map_y == 1,
          "CSB melee receipt reports the action and source target square");
    CHECK(result.hit_group && result.group_thing == (uint16_t)(4u << 10) &&
              result.creature_index == 1 && result.creature_hp_before == 43 &&
              result.damage >= 0 &&
              result.creature_hp_after ==
                  (result.damage >= result.creature_hp_before
                       ? 0 : result.creature_hp_before - result.damage),
          "CSB melee receipt reports the targeted C04 creature and native HP delta");
    {
        uint32_t seed;
        int found_miss = 0;
        for (seed = 1; seed < 8192u && !found_miss; ++seed) {
            CSB_V1_Champion *c = &profile.party_state.Champions[0];
            memset(c->SkillExperience, 0, sizeof(c->SkillExperience));
            memset(c->SkillTemporaryExperience, 0, sizeof(c->SkillTemporaryExperience));
            c->CurrentStamina = 0;
            profile.champion_pending_damage[0] = 0;
            profile.csbwin_random_seed = seed;
            test_put_le16(raw, 90u, 43u);
            if (csb_v1_runtime_perform_melee_action(
                    &profile, 0, DM1_ACTION_PUNCH, &result) &&
                result.performed && result.hit_group && !result.damage) {
                found_miss = c->SkillExperience[9] == 0u &&
                    profile.champion_pending_damage[0] == 1u;
                expected_random_seed = profile.csbwin_random_seed;
            }
        }
        CHECK(found_miss, "F0231 miss spends two or three stamina without hit XP");
    }
    profile.party_dir = 3;
    profile.party_state.Champions[0].Direction = 3;
    CHECK(csb_v1_runtime_perform_melee_action(
              &profile, 0, DM1_ACTION_PUNCH, &result) == 1 &&
              !result.performed &&
              profile.csbwin_random_seed == expected_random_seed,
          "CSB F0402 with no target returns false without consuming G0349");
}

static void test_csb_media029_f0308_luck_range(void)
{
    uint32_t seed;
    int observed_variant_difference = 0;

    printf("\n-- CSB MEDIA029 F0308 Luck range --\n");
    for (seed = 1u; seed < 8192u && !observed_variant_difference; ++seed) {
        struct CombatantChampionSnapshot_Compat towns_attacker;
        struct CombatantChampionSnapshot_Compat iigs_attacker;
        struct CombatantCreatureSnapshot_Compat defender;
        struct WeaponProfile_Compat weapon;
        struct CombatResult_Compat towns_result;
        struct CombatResult_Compat iigs_result;
        struct RngState_Compat towns_rng;
        struct RngState_Compat iigs_rng;

        memset(&towns_attacker, 0, sizeof(towns_attacker));
        memset(&iigs_attacker, 0, sizeof(iigs_attacker));
        memset(&defender, 0, sizeof(defender));
        memset(&weapon, 0, sizeof(weapon));
        memset(&towns_result, 0, sizeof(towns_result));
        memset(&iigs_result, 0, sizeof(iigs_result));

        towns_attacker.championIndex = 0;
        towns_attacker.currentHealth = 100;
        towns_attacker.dexterity = 0;
        towns_attacker.strengthActionHand = 100;
        towns_attacker.statisticLuck = 40;
        towns_attacker.statisticLuckMax = 100;
        towns_attacker.statisticLuckMin = 0;
        towns_attacker.useLegacyF0308LuckRange = 1;
        iigs_attacker = towns_attacker;
        iigs_attacker.useLegacyF0308LuckRange = 0;

        defender.creatureType = CREATURE_TYPE_GIANT_SCORPION;
        defender.dexterity = 80;
        defender.defense = 0;
        defender.doubledMapDifficulty = 30;
        defender.healthBefore = 200;
        weapon.hitProbability = 0;
        weapon.damageFactor = 32;

        if (!F0730_COMBAT_RngInit_Compat(&towns_rng, seed) ||
            !F0730_COMBAT_RngInit_Compat(&iigs_rng, seed) ||
            !F0735_COMBAT_ResolveChampionMelee_Compat(
                &towns_attacker, &weapon, &defender, &towns_rng,
                &towns_result) ||
            !F0735_COMBAT_ResolveChampionMelee_Compat(
                &iigs_attacker, &weapon, &defender, &iigs_rng,
                &iigs_result)) {
            continue;
        }
        observed_variant_difference =
            towns_attacker.statisticLuck != iigs_attacker.statisticLuck ||
            towns_result.luckyHit != iigs_result.luckyHit ||
            towns_result.damageApplied != iigs_result.damageApplied;
    }
    CHECK(observed_variant_difference,
          "F31 MEDIA029 uses M002_RANDOM(Luck), distinct from MEDIA722's doubled range");
}

static void test_csbwin_resume_file_applies_runtime_handoff(void)
{
    uint8_t bytes[4096];
    size_t size;
    char path[512];
    const char *tmp_root;
    FILE *fp;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_RuntimeProfile rejected_profile;

    size = test_build_full_csbwin_resume_fixture(bytes, sizeof(bytes), 0);
    CHECK(size == 4054u,
          "CSBWin resume file fixture builds full verified body");
    tmp_root = getenv("TMPDIR");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = getenv("TEMP");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = getenv("TMP");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = ".";
    snprintf(path, sizeof(path),
             "%s/firestaff_csbwin_resume_file_%lu_%p.sav",
             tmp_root, (unsigned long)size, (void *)&profile);
    remove(path);
    fp = fopen(path, "wb");
    CHECK(fp != NULL,
          "CSBWin resume file fixture opens temp file for write");
    if (fp) {
        CHECK(fwrite(bytes, 1u, size, fp) == size,
              "CSBWin resume file fixture writes all bytes");
        fclose(fp);
    }

    csb_v1_runtime_init(&profile, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(
              &profile, path, 0u) == 0,
          "CSBWin resume file applies verified body to runtime");
    CHECK(profile.game_time == 0x01020304u &&
              profile.party_x == 12 &&
              profile.party_y == 7 &&
              profile.party_dir == 3 &&
              profile.current_level == 4,
          "CSBWin resume file applies GAMEBLOCK2 pose and time");
    CHECK(profile.party_state_valid == 1 &&
              profile.party_state.ChampionCount == 2 &&
              strcmp(profile.party_state.Champions[0].Name, "TIGGY") == 0,
          "CSBWin resume file applies champion summaries");
    /* Imported fixture possessions are not an original equipment oracle. */
    CHECK(csb_v1_runtime_get_champion_skill_level(&profile, 0, 0x4007) == 5 &&
              profile.party_state.Champions[0].SkillExperience[7] == 8000u &&
              profile.party_state.Champions[0].SkillTemporaryExperience[7] == 1000,
          "CSBWin resume file preserves decoded skill XP into runtime levels");
    CHECK(profile.party_state.Champions[0].Portrait[0] == 0x80u &&
              profile.party_state.Champions[0].Portrait[463] ==
                  (uint8_t)(0x80u + (463u & 0x3fu)),
          "CSBWin resume file preserves decoded portrait bytes");
    CHECK(profile.csbwin_runtime_item16_count == 2u &&
              profile.csbwin_runtime_item16[0].monster_index == 0x1234u,
          "CSBWin resume file materializes ITEM16 records");
    CHECK(profile.timeline_queue.eventCount == 3,
          "CSBWin resume file materializes timer queue");

    csb_v1_runtime_init(&rejected_profile, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(
              &rejected_profile, path, size - 1u) == -1,
          "CSBWin resume file rejects over max_size without handoff");
    CHECK(rejected_profile.party_state_valid == 0 &&
              rejected_profile.timeline_queue.eventCount == 0,
          "CSBWin resume file max_size rejection leaves runtime unmodified");

    size = test_build_full_csbwin_resume_fixture(bytes, sizeof(bytes), 1);
    fp = fopen(path, "wb");
    CHECK(fp != NULL,
          "CSBWin corrupt resume fixture opens temp file for write");
    if (fp) {
        CHECK(fwrite(bytes, 1u, size, fp) == size,
              "CSBWin corrupt resume fixture writes all bytes");
        fclose(fp);
    }
    csb_v1_runtime_init(&rejected_profile, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(
              &rejected_profile, path, 0u) == -1,
          "CSBWin resume file rejects bad body checksum");
    CHECK(rejected_profile.party_state_valid == 0 &&
              rejected_profile.timeline_queue.eventCount == 0,
          "CSBWin resume file checksum rejection leaves runtime unmodified");
    remove(path);
}

static void test_csbwin_extended_resume_file_handoff(void)
{
    uint8_t bytes[8192];
    size_t prefix_size;
    size_t core_size;
    size_t total_size;
    char path[512];
    const char *tmp_root;
    FILE *fp;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_CSBWinExtendedFeaturesReport features;
    CSB_V1_CSBWinExtendedDSAReport dsa;
    CSB_V1_CSBWinExtendedTailReport tail;
    CSB_V1_CSBWin512BodyReport core_report;
    CSB_V1_ChaosMagicState dsa_state;

    printf("\n-- CSBWin extended resume runtime handoff --\n");
    prefix_size = test_build_csbwin_extended_prefix(bytes, sizeof(bytes));
    core_size = test_build_full_csbwin_resume_fixture(
        bytes + prefix_size, sizeof(bytes) - prefix_size, 0);
    total_size = prefix_size + core_size;
    CHECK(prefix_size != 0u && core_size == 4054u,
          "CSBWin extended fixture contains authenticated prefix and core body");
    memset(&features, 0, sizeof(features));
    memset(&dsa, 0, sizeof(dsa));
    memset(&tail, 0, sizeof(tail));
    CHECK(csb_v1_csbwin_512_inspect_extended_tail(
              bytes, prefix_size, &tail, &dsa, &features) ==
              CSB_V1_CSBWIN_EXTENDED_OK && tail.valid,
          "CSBWin extended fixture passes the production prefix inspector");
    memset(&core_report, 0, sizeof(core_report));
    CHECK(csb_v1_csbwin_512_verify_save_body(
              bytes + prefix_size, core_size, 0u, &core_report) ==
              CSB_V1_CSBWIN_512_OK,
          "CSBWin extended fixture keeps the core body at the tail boundary");
    csb_v1_chaos_init(&dsa_state);
    CHECK(csb_v1_chaos_import_extended_save_dsas(
              &dsa_state, bytes, (int)prefix_size) == 1,
          "CSBWin extended fixture imports opaque DSA words independently");
    csb_v1_chaos_cleanup(&dsa_state);
    tmp_root = getenv("TMPDIR");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = ".";
    snprintf(path, sizeof(path), "%s/firestaff_csbwin_extended_%p.sav",
             tmp_root, (void *)&profile);
    remove(path);
    fp = fopen(path, "wb");
    CHECK(fp != NULL && fwrite(bytes, 1u, total_size, fp) == total_size,
          "CSBWin extended fixture writes complete file");
    if (fp) fclose(fp);

    csb_v1_runtime_init(&profile, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(&profile, path, 0u) == 0,
          "CSBWin extended resume stages prefix and body together");
    CHECK(profile.csbwin_extended_features_valid == 1 &&
              profile.csbwin_extended_features_version == (uint8_t)'Z' &&
              profile.csbwin_extended_game_info_size == 4u &&
              strcmp(profile.csbwin_extended_game_info, "CSB!") == 0,
          "CSBWin ReadGameInfo bytes become owned runtime state");
    CHECK(profile.csbwin_extended_level_index_present == 1 &&
              profile.csbwin_extended_level_dsa_index[3][2] == 7u &&
              profile.csbwin_extended_level_dsa_index[63][31] == 9u &&
              profile.csbwin_extended_level_dsa_index[0][0] == 0xffffu,
          "CSBWin ReadDSALevelIndex table becomes owned runtime state");
    CHECK(profile.csbwin_extended_dsa_state.imported_action_count == 1 &&
              profile.csbwin_extended_dsa_state.imported_actions[0].dsa_id == 7u &&
              profile.csbwin_extended_dsa_state.imported_actions[0].state_index == 1u &&
              profile.csbwin_extended_dsa_state.imported_actions[0].program_word_count == 2 &&
              profile.csbwin_extended_dsa_state.imported_actions[0].program_words[0] == 0x1234u,
          "CSBWin ReadDSAs action words are retained as opaque runtime data");

    bytes[512u + 127u] ^= 0x01u; /* corrupt the RCS checksum, not core data */
    fp = fopen(path, "wb");
    CHECK(fp != NULL && fwrite(bytes, 1u, total_size, fp) == total_size,
          "CSBWin corrupt extended fixture writes complete file");
    if (fp) fclose(fp);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(&profile, path, 0u) == -1 &&
              profile.game_time == 0x01020304u &&
              profile.csbwin_extended_features_valid == 1 &&
              strcmp(profile.csbwin_extended_game_info, "CSB!") == 0,
          "invalid CSBWin extended prefix leaves prior runtime handoff intact");
    csb_v1_runtime_cleanup(&profile);
    remove(path);
}

static void test_csbwin_core_save_export_roundtrips_runtime(void)
{
    uint8_t fixture[8192];
    uint8_t exported[8192];
    uint8_t appended_tail[CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES];
    const uint32_t expool_record_id = 0x12003456u;
    const uint8_t *expool_payload = NULL;
    size_t expool_payload_size = 0u;
    size_t fixture_size;
    size_t core_size;
    size_t exported_size = 0u;
    uint32_t appended_hash;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_RuntimeProfile memory_loaded;
    CSB_V1_RuntimeProfile file_loaded;
    CSB_V1_RuntimeProfile native_loaded;
    CSB_V1_CSBWin512BodyReport report;
    char path[512];
    char native_path[512];
    const char *tmp_root;

    fixture_size = test_build_full_csbwin_resume_fixture(
        fixture, sizeof(fixture), 0);
    CHECK(fixture_size == 4054u,
          "CSBWin export fixture builds a verified source body");
    core_size = fixture_size;
    test_write_appended_expool_tail(appended_tail, expool_record_id);
    memcpy(fixture + fixture_size, appended_tail, sizeof(appended_tail));
    fixture_size += sizeof(appended_tail);
    appended_hash = test_fnv1a32_bytes(appended_tail, sizeof(appended_tail));

    csb_v1_runtime_init(&profile, NULL);
    CHECK(csb_v1_csbwin_512_verify_save_body(
              fixture, fixture_size, 0u, &report) ==
              CSB_V1_CSBWIN_512_OK,
          "CSBWin export fixture verifies before runtime handoff");
    CHECK(csb_v1_runtime_apply_csbwin_resume_report(&profile, &report) == 0,
          "CSBWin export fixture applies to runtime first");
    CHECK(profile.csbwin_header_tail_valid == 1 &&
              profile.csbwin_header_byte22808[0] == 0x40u &&
              profile.csbwin_header_byte22808[131] ==
                  (uint8_t)(0x40u + (131u & 0x3Fu)),
          "CSBWin resume stores imported GAMEBLOCK1 tail bytes in runtime");
    CHECK(report.required_size == core_size &&
              report.appended_size == sizeof(appended_tail) &&
              report.appended_preserved_size == sizeof(appended_tail) &&
              report.appended_fnv1a == appended_hash &&
              memcmp(report.appended_preserved,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "CSBWin resume report preserves appended save tail bytes");
    CHECK(profile.csbwin_appended_tail_valid == 1 &&
              profile.csbwin_appended_tail_size == sizeof(appended_tail) &&
              profile.csbwin_appended_tail_preserved_size ==
                  sizeof(appended_tail) &&
              profile.csbwin_appended_tail_fnv1a == appended_hash &&
              memcmp(profile.csbwin_appended_tail,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "CSBWin resume stores appended tail bytes in runtime");
    CHECK(csb_v1_runtime_locate_csbwin_appended_expool_record(
              &profile,
              expool_record_id,
              &expool_payload,
              &expool_payload_size) == 1 &&
              expool_payload_size == 8u &&
              expool_payload == profile.csbwin_appended_tail + 12u &&
              expool_payload[0] == 0x71u &&
              expool_payload[5] == 0x82u &&
              expool_payload[7] == 0x84u,
          "CSBWin resume exposes appended Expool record payload in runtime");
    CHECK(csb_v1_runtime_locate_csbwin_appended_expool_record(
              &profile,
              expool_record_id + 1u,
              &expool_payload,
              &expool_payload_size) == 0,
          "CSBWin runtime appended Expool lookup rejects missing records");

    memset(&profile.pc34_party_scents, 0, sizeof(profile.pc34_party_scents));
    profile.pc34_party_scents.count = 2u;
    profile.pc34_party_scents.firstScentIndex = 0u;
    profile.pc34_party_scents.lastScentIndex = 2u;
    profile.pc34_party_scents.entries[0] =
        (DM1_V1_NeedsScentPc34Compat){ .mapX = 17u, .mapY = 9u, .mapIndex = 4u, .strength = 24u };
    profile.pc34_party_scents.entries[1] =
        (DM1_V1_NeedsScentPc34Compat){ .mapX = 3u, .mapY = 21u, .mapIndex = 12u, .strength = 71u };
    profile.csbwin_character_tail_magic_footprints_active = 3u;
    profile.party_state.LeaderHandThing = 0x2202u;
    profile.party_z = 1;
    profile.current_level = 6;
    CHECK(csb_v1_runtime_export_csbwin_core_save_to_memory(
              &profile, exported, sizeof(exported), &exported_size) == 0,
          "CSBWin core export writes bounded memory bytes");
    CHECK(exported_size == fixture_size,
          "CSBWin core export preserves core prefix byte size");
    memset(&report, 0, sizeof(report));
    CHECK(csb_v1_csbwin_512_verify_save_body(
              exported, exported_size, 0u, &report) ==
              CSB_V1_CSBWIN_512_OK,
          "CSBWin core export bytes verify through the 512-byte body gate");
    CHECK(report.game_time == profile.game_time &&
              report.num_character == 2u &&
              report.party_level == 6u &&
              report.object_in_hand == 0x2202u,
          "CSBWin core export report preserves runtime time, current level, champions, and live hand object");
    CHECK(report.character_tail_num_footprint_entries == 2u &&
              report.character_tail_first_magic_footprint == 0u &&
              report.character_tail_last_magic_footprint == 2u &&
              report.character_tail_party_footprints[0] == (17u | (9u << 5) | (4u << 10)) &&
              report.character_tail_party_footprints[1] == (3u | (21u << 5) | (12u << 10)) &&
              report.character_tail_byte13220[0] == 24u &&
              report.character_tail_byte13220[1] == 71u &&
              report.character_tail_magic_footprints_active == 3u,
          "CSBWin export writes native scent words, strengths and footprint duration");
    CHECK(report.item16_summary_total ==
              profile.csbwin_item16_summary_total,
          "CSBWin core export report preserves ITEM16 summary count");
    CHECK(report.timer_summary_total == 3u &&
              report.timer_queue_summary_total == 3u,
          "CSBWin core export report preserves live timer counts");
    CHECK(report.timer_queue[0] < 3u &&
              report.timer_queue[1] < 3u &&
              report.timer_queue[2] < 3u,
          "CSBWin core export report writes bounded timer queue indexes");
    CHECK(report.header.public_fields.csbwin_byte22808[0] == 0x40u &&
              report.header.public_fields.csbwin_byte22808[131] ==
                  (uint8_t)(0x40u + (131u & 0x3Fu)),
          "CSBWin core export preserves imported GAMEBLOCK1 tail bytes");
    CHECK(report.appended_size == sizeof(appended_tail) &&
              report.appended_fnv1a == appended_hash &&
              memcmp(report.appended_preserved,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "CSBWin core export preserves appended save tail bytes");

    csb_v1_runtime_init(&memory_loaded, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_report(
              &memory_loaded, &report) == 0,
          "CSBWin exported memory report re-imports into runtime");
    CHECK(memory_loaded.game_time == profile.game_time &&
              memory_loaded.party_x == profile.party_x &&
              memory_loaded.party_state_valid == 1 &&
              memory_loaded.party_state.LeaderHandThing == 0x2202u &&
              strcmp(memory_loaded.party_state.Champions[0].Name,
                     profile.party_state.Champions[0].Name) == 0 &&
              memory_loaded.csbwin_runtime_item16_count == 2u &&
              memory_loaded.timeline_queue.eventCount == 3,
          "CSBWin exported memory roundtrip restores runtime resume and hand state");
    CHECK(memory_loaded.pc34_party_scents.count == 2u &&
              memory_loaded.pc34_party_scents.entries[0].mapX == 17u &&
              memory_loaded.pc34_party_scents.entries[1].mapY == 21u &&
              memory_loaded.pc34_party_scents.entries[1].strength == 71u &&
              memory_loaded.csbwin_character_tail_magic_footprints_active == 3u,
          "CSBWin save reload restores live footprints and scent list");
    CHECK(memory_loaded.csbwin_header_tail_valid == 1 &&
              memory_loaded.csbwin_header_byte22808[0] == 0x40u &&
              memory_loaded.csbwin_header_byte22808[131] ==
                  (uint8_t)(0x40u + (131u & 0x3Fu)),
          "CSBWin exported memory roundtrip keeps header-tail runtime state");
    CHECK(memory_loaded.csbwin_appended_tail_valid == 1 &&
              memory_loaded.csbwin_appended_tail_fnv1a == appended_hash &&
              memcmp(memory_loaded.csbwin_appended_tail,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "CSBWin exported memory roundtrip keeps appended-tail runtime state");
    expool_payload = NULL;
    expool_payload_size = 0u;
    CHECK(csb_v1_runtime_locate_csbwin_appended_expool_record(
              &memory_loaded,
              expool_record_id,
              &expool_payload,
              &expool_payload_size) == 1 &&
              expool_payload_size == 8u &&
              expool_payload[7] == 0x84u,
          "CSBWin exported memory roundtrip keeps appended Expool lookup");

    exported_size = 123u;
    CHECK(csb_v1_runtime_export_csbwin_core_save_to_memory(
              &profile, exported, fixture_size - 1u, &exported_size) == -1 &&
              exported_size == 0u,
          "CSBWin core export rejects undersized output buffers");
    CHECK(csb_v1_runtime_export_csbwin_core_save_to_memory(
              NULL, exported, sizeof(exported), &exported_size) == -1,
          "CSBWin core export rejects NULL profile");

    tmp_root = getenv("TMPDIR");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = getenv("TEMP");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = getenv("TMP");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = ".";
    snprintf(path, sizeof(path),
             "%s/firestaff_csbwin_core_export_%lu_%p.sav",
             tmp_root, (unsigned long)fixture_size, (void *)&profile);
    remove(path);
    CHECK(csb_v1_runtime_export_csbwin_core_save_to_path(
              &profile, path) == 0,
          "CSBWin core export writes a file-backed core save");
    csb_v1_runtime_init(&file_loaded, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_file(
              &file_loaded, path, 0u) == 0,
          "CSBWin exported file re-imports through resume-file loader");
    CHECK(file_loaded.game_time == profile.game_time &&
              file_loaded.party_state_valid == 1 &&
              strcmp(file_loaded.party_state.Champions[1].Name, "BORIS") == 0 &&
              file_loaded.timeline_queue.eventCount == 3,
          "CSBWin exported file roundtrip restores champion and timer state");
    remove(path);

    snprintf(native_path, sizeof(native_path),
             "%s/firestaff_csbwin_header_tail_native_%lu_%p.fsav",
             tmp_root, (unsigned long)fixture_size, (void *)&profile);
    remove(native_path);
    CHECK(csb_v1_runtime_save_game_to_path(&profile, native_path) == 0,
          "Firestaff native CSB save writes imported CSBWin header-tail state");
    csb_v1_runtime_init(&native_loaded, NULL);
    CHECK(csb_v1_runtime_load_game_from_path(&native_loaded, native_path) == 0,
          "Firestaff native CSB load restores imported CSBWin runtime state");
    CHECK(native_loaded.csbwin_header_tail_valid == 1 &&
              native_loaded.csbwin_header_byte22808[0] == 0x40u &&
              native_loaded.csbwin_header_byte22808[131] ==
                  (uint8_t)(0x40u + (131u & 0x3Fu)),
          "Firestaff native CSB save/load preserves CSBWin header-tail bytes");
    CHECK(native_loaded.csbwin_appended_tail_valid == 1 &&
              native_loaded.csbwin_appended_tail_size ==
                  sizeof(appended_tail) &&
              native_loaded.csbwin_appended_tail_fnv1a == appended_hash &&
              memcmp(native_loaded.csbwin_appended_tail,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "Firestaff native CSB save/load preserves appended CSBWin tail");
    CHECK(native_loaded.party_state.LeaderHandThing == 0x2202u,
          "Firestaff native CSB save/load preserves live leader-hand object");
    expool_payload = NULL;
    expool_payload_size = 0u;
    CHECK(csb_v1_runtime_locate_csbwin_appended_expool_record(
              &native_loaded,
              expool_record_id,
              &expool_payload,
              &expool_payload_size) == 1 &&
              expool_payload_size == 8u &&
              expool_payload[0] == 0x71u &&
              expool_payload[7] == 0x84u,
          "Firestaff native CSB save/load preserves appended Expool lookup");
    memset(exported, 0, sizeof(exported));
    exported_size = 0u;
    CHECK(csb_v1_runtime_export_csbwin_core_save_to_memory(
              &native_loaded, exported, sizeof(exported), &exported_size) == 0,
          "CSBWin core export works after Firestaff native save/load");
    memset(&report, 0, sizeof(report));
    CHECK(csb_v1_csbwin_512_verify_save_body(
              exported, exported_size, 0u, &report) ==
              CSB_V1_CSBWIN_512_OK &&
              report.header.public_fields.csbwin_byte22808[0] == 0x40u &&
              report.header.public_fields.csbwin_byte22808[131] ==
                  (uint8_t)(0x40u + (131u & 0x3Fu)) &&
              report.appended_fnv1a == appended_hash &&
              memcmp(report.appended_preserved,
                     appended_tail,
                     sizeof(appended_tail)) == 0,
          "CSBWin export after native load keeps header and appended tails");
    remove(native_path);
}

static void test_csbwin_resume_restores_appended_dsa_tracing(void)
{
    uint8_t bytes[8192];
    uint8_t tail[CSB_V1_CSBWIN_EXPOOL_BLOCK_BYTES];
    size_t size;
    CSB_V1_CSBWin512BodyReport body;
    CSB_V1_CSBWinDSATracingReport tracing;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_RuntimeProfile file_profile;
    char path[512];
    const char *tmp_root;
    FILE *fp;

    size = test_build_full_csbwin_resume_fixture(bytes, sizeof(bytes), 0);
    CHECK(size == 4054u,
          "CSBWin DSA tracing fixture builds a verified core body");
    test_write_appended_dsa_tracing_tail(tail);
    memcpy(bytes + size, tail, sizeof(tail));
    size += sizeof(tail);
    memset(&body, 0, sizeof(body));
    CHECK(csb_v1_csbwin_512_verify_save_body(bytes, size, 0u, &body) ==
              CSB_V1_CSBWIN_512_OK,
          "CSBWin DSA tracing fixture verifies with its EXPOOL tail");
    csb_v1_runtime_init(&profile, NULL);
    CHECK(csb_v1_runtime_apply_csbwin_resume_report(&profile, &body) == 0,
          "CSBWin resume report accepts a verified DSA tracing tail");
    memset(&tracing, 0, sizeof(tracing));
    CHECK(csb_v1_runtime_get_csbwin_dsa_tracing(&profile, &tracing) == 0 &&
              tracing.valid == 1 && tracing.present == 1 &&
              tracing.record_id == CSB_V1_CSBWIN_DSA_TRACING_RECORD_ID &&
              tracing.payload_bytes == 32u && tracing.enabled_dsa_count == 4u &&
              tracing.words[0] == 0x80000001u &&
              tracing.words[1] == 0x00000002u &&
              tracing.words[7] == 0x00000080u,
          "CSBWin resume report materializes DSA.cpp tracing words from EXPOOL");
    csb_v1_runtime_cleanup(&profile);

    tmp_root = getenv("TMPDIR");
    if (!tmp_root || tmp_root[0] == '\0') tmp_root = ".";
    snprintf(path, sizeof(path), "%s/firestaff_csbwin_dsa_%lu.sav",
             tmp_root, (unsigned long)size);
    remove(path);
    fp = fopen(path, "wb");
    CHECK(fp != NULL, "CSBWin DSA tracing fixture opens a temporary save");
    if (fp) {
        CHECK(fwrite(bytes, 1u, size, fp) == size,
              "CSBWin DSA tracing fixture writes its complete save");
        fclose(fp);
        csb_v1_runtime_init(&file_profile, NULL);
        CHECK(csb_v1_runtime_apply_csbwin_resume_file(
                  &file_profile, path, 0u) == 0,
              "CSBWin file resume accepts a verified DSA tracing tail");
        memset(&tracing, 0, sizeof(tracing));
        CHECK(csb_v1_runtime_get_csbwin_dsa_tracing(
                  &file_profile, &tracing) == 0 &&
                  tracing.present == 1 && tracing.enabled_dsa_count == 4u &&
                  tracing.words[7] == 0x00000080u,
              "CSBWin file resume materializes DSA tracing words from EXPOOL");
        csb_v1_runtime_cleanup(&file_profile);
    }
    remove(path);
}

static void setup_offparty_group_fixture(
    CSB_V1_RuntimeProfile *profile,
    CSB_V1_DungeonData *dungeon,
    uint8_t *raw,
    size_t raw_size)
{
    int i;

    make_real_format_square_event_dungeon(dungeon, raw, raw_size);
    dungeon->level_count = 2;
    dungeon->level_widths[1] = 3;
    dungeon->level_heights[1] = 3;
    dungeon->level_offsets[1] = 9;
    dungeon->square_first_thing_base = 120;
    dungeon->square_first_thing_count = 2;
    dungeon->thing_data_bases[4] = 124;
    dungeon->thing_type_counts[4] = 1;

    /* Two 3x3 maps share the source format column-count table at byte 76.
     * The sole C04 starts on map 1, with a reserved thing-list slot for its
     * random one-step destination. */
    for (i = 0; i < 6; ++i) test_put_le16(raw, 76 + i * 2, 0u);
    raw[dungeon->level_offsets[1] + real_format_square_offset(1, 1)] =
        (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 84, 0u); /* Map 1, column X=1. */
    test_put_le16(raw, 120, (uint16_t)(4u << 10));
    test_put_le16(raw, 122, 0xffffu);
    test_put_le16(raw, 124, 0xfffeu); /* C04.Next */
    raw[128] = 2u;                   /* C02 Giggler, MovementTicks=3. */
    raw[129] = 0xffu;
    test_put_le16(raw, 130, 40u);
    test_put_le16(raw, 138, 0u);     /* C0 wandering behavior. */

    csb_v1_runtime_init(profile, NULL);
    profile->chaos_magic.magic_initialized = 1;
    profile->dungeon_handle = dungeon;
    profile->variant_id = CSB_V1_VARIANT_ST20_EN; /* MEDIA240 */
    profile->current_level = 0;
    profile->game_time = 55u;
    profile->timeline_queue.gameTick = profile->game_time;
    profile->champion_count = 1;
    profile->csbwin_random_seed_valid = 1;
    profile->csbwin_random_seed = 0x5ca1ab1eu;
}

static void test_offparty_group_events_use_media240_random_step(void)
{
    static const int permitted_events[] = {
        DM1_EVENT_UPDATE_ASPECT_GROUP,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_0,
        DM1_EVENT_UPDATE_BEHAVIOR_GROUP,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0
    };
    static const int ignored_events[] = {
        DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE,
        DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE,
        DM1_EVENT_GROUP_REACTION_PARTY_IS_ADJACENT,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_1,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_2,
        DM1_EVENT_UPDATE_ASPECT_CREATURE_3,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_1,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_2,
        DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3
    };
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    const uint32_t initial_seed = 0x5ca1ab1eu;
    const uint32_t expected_seed = initial_seed * UINT32_C(0xbb40e62d) + 11u;
    const int expected_direction = (int)((expected_seed >> 8) & 3u);
    const int expected_x = 1 + dx[expected_direction];
    const int expected_y = 1 + dy[expected_direction];
    struct DM1CreatureInfo_Compat creature_info;
    size_t i;

    printf("\n-- CSB MEDIA240 off-party group events --\n");
    CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(2, &creature_info) == 1,
          "off-party fixture resolves Giggler MovementTicks from G0243");

    for (i = 0; i < sizeof(permitted_events) / sizeof(permitted_events[0]);
         ++i) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct DM1_Event_V1 event;
        int c37_index;
        const struct DM1_Event_V1 *c37;

        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        memset(&event, 0, sizeof(event));
        event.type = (uint8_t)permitted_events[i];
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1;
        event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "off-party allowed event enters the shared timeline");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "off-party allowed event dispatches once");
        c37_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        c37 = c37_index >= 0
            ? &profile.timeline_queue.events[c37_index]
            : NULL;
        CHECK(profile.csbwin_random_seed == expected_seed,
              "off-party C32/C33/C37/C38 consumes exactly one shared RNG draw");
        CHECK(csb_v1_dungeon_get_first_thing(
                  &dungeon, 1, expected_x, expected_y) == (4 << 10),
              "off-party event moves its group in the one selected direction");
        CHECK(c37 && c37->type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
                  DM1_MAP_TIME_MAP(c37->map_time) == 1u &&
                  c37->b_mapX == expected_x && c37->b_mapY == expected_y &&
                  DM1_MAP_TIME_TIME(c37->map_time) ==
                      profile.game_time - 1u + 16u &&
                  c37->priority == (uint8_t)(255u - creature_info.movementTicks),
              "off-party group schedules C37 after MEDIA240 max(map gap, movement) delay");
        CHECK(profile.active_group_state_count == 0u,
              "off-party generic movement does not create ActiveGroup state");
    }

    {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct DM1_Event_V1 event;
        int c37_index;
        const struct DM1_Event_V1 *c37;

        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        raw[dungeon.level_offsets[1] +
            real_format_square_offset(expected_x, expected_y)] = 0u;
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1;
        event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1,
              "off-party blocked C37 attempt dispatches once");
        c37_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        c37 = c37_index >= 0
            ? &profile.timeline_queue.events[c37_index]
            : NULL;
        CHECK(profile.csbwin_random_seed == expected_seed &&
                  csb_v1_dungeon_get_first_thing(
                      &dungeon, 1, 1, 1) == (4 << 10),
              "off-party blocked attempt still consumes one draw and stays put");
        CHECK(c37 && c37->b_mapX == 1 && c37->b_mapY == 1 &&
                  DM1_MAP_TIME_TIME(c37->map_time) ==
                      profile.game_time - 1u + 16u,
              "off-party blocked attempt reschedules C37 at its current square");
    }

    for (i = 0; i < sizeof(ignored_events) / sizeof(ignored_events[0]); ++i) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct DM1_Event_V1 event;

        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        memset(&event, 0, sizeof(event));
        event.type = (uint8_t)ignored_events[i];
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1;
        event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1,
              "off-party disallowed event dispatches without normal group AI");
        CHECK(profile.csbwin_random_seed == initial_seed &&
                  find_queued_event_type(
                      &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP) < 0 &&
                  csb_v1_dungeon_get_first_thing(
                      &dungeon, 1, 1, 1) == (4 << 10),
              "off-party C29-C31/C34-C36/C39-C41 events are ignored");
    }
}

/* ReDMCSB MEDIA357 DUNGEON.C G0243 supplies these F20E/F20J movement ticks.
 * Exercise the runtime scheduler so both C37 priority and MEDIA240 delay
 * would fail if any CSB entry regressed to the shared DM1 profile value. */
static void test_offparty_group_c37_uses_media357_movement_ticks(void)
{
    static const uint8_t creature_types[] = {
        18u, 19u, 20u, 21u, 22u, 23u, 24u, 25u, 26u
    };
    static const uint8_t movement_ticks[] = {
        14u, 5u, 25u, 7u, 10u, 12u, 13u, 12u, 12u
    };
    size_t i;

    printf("\n-- CSB MEDIA357 off-party MovementTicks --\n");
    for (i = 0; i < sizeof(creature_types) / sizeof(creature_types[0]); ++i) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct DM1_Event_V1 event;
        const struct DM1_Event_V1 *c37;
        int c37_index;
        uint32_t expected_delay = (uint32_t)movement_ticks[i] * 2u;

        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        profile.variant_id = CSB_V1_VARIANT_ST_F20E; /* MEDIA357 F20E. */
        raw[128] = creature_types[i]; /* C04 CreatureType. */
        if (expected_delay < 16u) expected_delay = 16u;

        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1u;
        event.b_mapY = 1u;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1,
              "MEDIA357 creature C37 dispatches one off-party update");

        c37_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        c37 = c37_index >= 0
            ? &profile.timeline_queue.events[c37_index]
            : NULL;
        CHECK(c37 && c37->priority ==
                  (uint8_t)(255u - movement_ticks[i]),
              "off-party C37 priority matches its CSB MEDIA357 movement ticks");
        CHECK(c37 && DM1_MAP_TIME_TIME(c37->map_time) ==
                  profile.game_time - 1u + expected_delay,
              "off-party C37 delay matches twice CSB MovementTicks or map gap");
    }

    {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[192];
        struct DM1_Event_V1 event;
        const struct DM1_Event_V1 *c37;
        int c37_index;

        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        profile.variant_id = CSB_V1_VARIANT_FMTOWNS_EN; /* MEDIA720 F31E. */
        raw[128] = 26u; /* MEDIA720 marks C26 Grey Lord immobile (255). */
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1u;
        event.b_mapY = 1u;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
                  csb_v1_runtime_tick_v1(&profile) == 1,
              "MEDIA720 F31E C26 dispatches one off-party C37 update");
        c37_index = find_queued_event_type(
            &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
        c37 = c37_index >= 0
            ? &profile.timeline_queue.events[c37_index]
            : NULL;
        CHECK(c37 && c37->priority == 0u,
              "MEDIA720 C26 C37 priority uses immobile MovementTicks=255");
        CHECK(c37 && DM1_MAP_TIME_TIME(c37->map_time) ==
                  profile.game_time - 1u + 510u,
              "MEDIA720 C26 off-party delay uses twice MovementTicks");
    }
}

/* ReDMCSB G0243: C22 has Ranges=0x4344, Properties=0xBDF9
 * (Wariness 11). C18 has Properties=0x7AFF (Wariness 7).
 * F0202 blocks only the wary creature when F0139 excludes its type. */
static void check_offparty_teleporter_wariness(uint8_t creature_type,
                                               int movement_ticks,
                                               int should_cross)
{
    const uint16_t group_thing = (uint16_t)(4u << 10);
    const uint16_t teleporter_thing = (uint16_t)(1u << 10);
    const uint32_t initial_seed = 6u;
    uint32_t expected_seed =
        initial_seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[192];
    struct DM1_Event_V1 event;
    int event_index;

    setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
    profile.variant_id = CSB_V1_VARIANT_ST_F20E; /* MEDIA357 F20E. */
    /* Keep map 0's type catalogue distinct from map 1's square bytes. */
    dungeon.level_offsets[1] = 32;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[4] = 128;
    dungeon.thing_data_bases[1] = 144;
    dungeon.thing_type_counts[1] = 1;
    dungeon.map_creature_type_count[0] = 0; /* Target map excludes C22. */
    profile.csbwin_random_seed = initial_seed; /* F0209 chooses east. */

    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] |= 0x10u;
    raw[dungeon.level_offsets[1] + real_format_square_offset(2, 1)] =
        (uint8_t)((5u << 5) | 0x08u | 0x10u); /* Open group-scope C05. */
    test_put_le16(raw, 76, 0u);
    test_put_le16(raw, 78, 0u);
    test_put_le16(raw, 80, 0u);
    test_put_le16(raw, 82, 0u);
    test_put_le16(raw, 84, 0u);
    test_put_le16(raw, 86, 1u);
    test_put_le16(raw, 120, group_thing);
    test_put_le16(raw, 122, teleporter_thing);
    test_put_le16(raw, 124, 0xffffu);

    test_put_le16(raw, 128, 0xfffeu); /* C04.Next */
    raw[132] = creature_type;          /* C04 type from G0243. */
    raw[133] = 0xffu;
    test_put_le16(raw, 134, 40u);
    test_put_le16(raw, 142, 0u);
    test_put_le16(raw, 144, 0xfffeu); /* C05.Next */
    test_put_le16(raw, 146, 0x2042u); /* Open to map 0, square (2,2). */
    test_put_le16(raw, 148, (uint16_t)(2u | (2u << 5)));

    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
    event.priority = (uint8_t)(255u - 10u);
    event.b_mapX = 1;
    event.b_mapY = 1;
    if (should_cross) {
        struct DM1ActiveGroup_Compat active;
        struct DungeonGroup_Compat group;
        struct DM1CreatureInfo_Compat info;
        struct RngState_Compat rng;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        memset(&active, 0, sizeof(active));
        memset(&group, 0, sizeof(group));
        group.creatureType = creature_type;
        rng.seed = expected_seed;
        CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(creature_type, &info) &&
                  F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                      &active, &group, &info, -1, 0, profile.game_time,
                      &rng, &aspect),
              "F0183 source aspect oracle accepts the arriving creature");
        expected_seed = rng.seed;
    }
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "off-party C37 processes one controlled eastward attempt");
    CHECK(profile.csbwin_random_seed == expected_seed,
          "off-party C05 consumes source draws for the move and any F0183 entry");
    if (should_cross) {
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 1, 1, 1) ==
                  THING_ENDOFLIST &&
                  csb_v1_dungeon_get_first_thing(&dungeon, 1, 2, 1) ==
                      teleporter_thing &&
                  csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) ==
                      group_thing,
              "F0202 admits the non-wary creature through C05");
        CHECK(profile.active_group_state_count == 1u,
              "C05 handoff creates ActiveGroup state on the party map");
    } else {
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 1, 1, 1) ==
                  group_thing &&
                  csb_v1_dungeon_get_first_thing(&dungeon, 1, 2, 1) ==
                      teleporter_thing &&
                  csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) < 0,
              "F0202 blocks the wary Demon at the excluded target map");
        CHECK(profile.active_group_state_count == 0u,
              "blocked C05 does not create active-group ownership");
    }
    event_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    CHECK(event_index >= 0 &&
              DM1_MAP_TIME_MAP(
                  profile.timeline_queue.events[event_index].map_time) ==
                      (unsigned)(should_cross ? 0 : 1) &&
              profile.timeline_queue.events[event_index].b_mapX ==
                      (unsigned)(should_cross ? 2 : 1) &&
              profile.timeline_queue.events[event_index].b_mapY ==
                      (unsigned)(should_cross ? 2 : 1) &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[event_index].map_time) ==
                      profile.game_time - 1u +
                      (unsigned)(should_cross ? 1 : movement_ticks * 2) &&
              profile.timeline_queue.events[event_index].priority ==
                      (unsigned)(255 - movement_ticks),
          "C37 ownership, priority and delay follow the F0202 outcome");
}

static void test_offparty_teleporter_uses_creature_wariness(void)
{
    printf("\n-- CSB off-party C05 wariness --\n");
    check_offparty_teleporter_wariness(22u, 10, 0); /* Demon */
    check_offparty_teleporter_wariness(18u, 14, 1); /* Ruster */
}

static void test_offparty_group_teleporter_hands_off_to_party_map(void)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    const uint16_t group_thing = (uint16_t)(4u << 10);
    const uint16_t teleporter_thing = (uint16_t)(1u << 10);
    const uint32_t initial_seed = 0x5ca1ab1eu;
    uint32_t expected_seed =
        initial_seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
    const int direction = (int)((expected_seed >> 8) & 3u);
    const int target_x = 1 + dx[direction];
    const int target_y = 1 + dy[direction];
    const int target_precedes_group =
        target_x < 1 || (target_x == 1 && target_y < 1);
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeActiveGroupState *active_group = NULL;
    struct DM1_Event_V1 event;
    struct DM1CreatureInfo_Compat creature_info;
    uint8_t raw[192];
    int i;
    int c37_index;

    setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_count = 3; /* Two lists plus F0163 reserve. */
    dungeon.thing_data_bases[4] = 128;
    dungeon.thing_data_bases[1] = 144;
    dungeon.thing_type_counts[1] = 1;

    /* Preserve authentic map-1 column-major Thing-list indexing: the group
     * starts at (1,1), and the admitted random step lands on this C05. */
    raw[dungeon.level_offsets[1] + real_format_square_offset(1, 1)] |= 0x10u;
    raw[dungeon.level_offsets[1] +
        real_format_square_offset(target_x, target_y)] =
        (uint8_t)((5u << 5) | 0x08u | 0x10u);
    test_put_le16(raw, 76, 0u);
    test_put_le16(raw, 78, 0u);
    test_put_le16(raw, 80, 0u);
    test_put_le16(raw, 82, 0u);
    test_put_le16(raw, 84, (uint16_t)(target_x == 0 ? 1u : 0u));
    test_put_le16(raw, 86,
                  (uint16_t)(1u + (target_x == 0 ? 1u : 0u)));
    test_put_le16(raw, 120,
                  target_precedes_group ? teleporter_thing : group_thing);
    test_put_le16(raw, 122,
                  target_precedes_group ? group_thing : teleporter_thing);
    test_put_le16(raw, 124, 0xffffu);

    test_put_le16(raw, 128, 0xfffeu); /* C04.Next */
    raw[132] = 2u;                    /* C02 Giggler */
    raw[133] = 0xffu;
    test_put_le16(raw, 134, 40u);
    test_put_le16(raw, 142, 5u);      /* Useless C5 behavior */
    test_put_le16(raw, 144, 0xfffeu); /* C05.Next */
    test_put_le16(raw, 146, 0x2042u); /* Open creature-scope C05 to (2,2). */
    test_put_le16(raw, 148, (uint16_t)(2u | (2u << 5))); /* Map 0 (2,2) */

    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
    event.b_mapX = 1;
    event.b_mapY = 1;
    CHECK(F0890d_ORCH_GetCreatureInfoPc34Compat(2, &creature_info) == 1,
          "off-party handoff fixture resolves authentic Giggler timing");
    {
        /* F0183 clears the active aspects and calls F0179(false) before
         * F0180 queues C37. Account for the source aspect RNG draws. */
        struct DM1ActiveGroup_Compat active;
        struct DungeonGroup_Compat group;
        struct RngState_Compat rng;
        DM1_V1_F0179_CreatureAspectUpdateReceipt_PC34 aspect;
        memset(&active, 0, sizeof(active));
        memset(&group, 0, sizeof(group));
        group.creatureType = 2;
        group.count = 0;
        rng.seed = expected_seed;
        CHECK(F0179_DM1_GROUP_GetCreatureAspectUpdateTime_Compat(
                  &active, &group, &creature_info, -1, 0,
                  profile.game_time, &rng, &aspect) == 1,
              "F0183 source aspect oracle accepts the new Giggler");
        expected_seed = rng.seed;
    }
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0 &&
              csb_v1_runtime_tick_v1(&profile) == 1,
          "off-party C37 traverses an open creature-scope C05 to map 0");
    CHECK(profile.csbwin_random_seed == expected_seed,
          "party-map handoff consumes F0209 and F0183/F0179 draws");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) == group_thing,
          "F0267 links the teleported C04 to the destination map Thing chain");
    CHECK(csb_v1_dungeon_get_first_thing(
              &dungeon, 1, target_x, target_y) == teleporter_thing,
          "F0267 leaves the source C05 as owner of its original square chain");
    for (i = 0; i < (int)CSB_V1_RUNTIME_ACTIVE_GROUP_CAP; ++i) {
        CSB_V1_RuntimeActiveGroupState *candidate =
            &profile.active_group_state[i];
        if (candidate->valid && candidate->group_thing == group_thing) {
            active_group = candidate;
            break;
        }
    }
    CHECK(active_group && active_group->map_index == 0 &&
              active_group->map_x == 2 && active_group->map_y == 2 &&
              active_group->last_move_time ==
                  (profile.game_time - 1u) - 127u,
          "F0183 creates active-group ownership on the party map");
    CHECK((test_get_le16(raw, 142) & 0x000fu) == 0u,
          "F0180 resets useless group behavior before party-map C37");
    c37_index = find_queued_event_type(
        &profile, DM1_EVENT_UPDATE_BEHAVIOR_GROUP);
    CHECK(profile.timeline_queue.eventCount == 1 && c37_index >= 0 &&
              DM1_MAP_TIME_MAP(
                  profile.timeline_queue.events[c37_index].map_time) == 0u &&
              DM1_MAP_TIME_TIME(
                  profile.timeline_queue.events[c37_index].map_time) ==
                  profile.game_time &&
              profile.timeline_queue.events[c37_index].b_mapX == 2 &&
              profile.timeline_queue.events[c37_index].b_mapY == 2 &&
              profile.timeline_queue.events[c37_index].priority ==
                  (uint8_t)(255u - creature_info.movementTicks),
          "F0180 replaces off-party C37 with one active C37 at GameTime+1");

    /* F0267's destination-collision path owns the detached group through
     * C60/C61. F0209 must not leave the old off-party C37 behind. */
    {
        CSB_V1_RuntimeProfile deferred_profile;
        CSB_V1_DungeonData deferred_dungeon;
        struct DM1_Event_V1 deferred_event;
        uint8_t deferred_raw[192];

        setup_offparty_group_fixture(
            &deferred_profile, &deferred_dungeon,
            deferred_raw, sizeof(deferred_raw));
        deferred_profile.party_x = 2;
        deferred_profile.party_y = 2;
        deferred_dungeon.square_first_thing_count = 3;
        deferred_dungeon.thing_data_bases[4] = 128;
        deferred_dungeon.thing_data_bases[1] = 144;
        deferred_dungeon.thing_type_counts[1] = 1;
        deferred_raw[deferred_dungeon.level_offsets[1] +
                     real_format_square_offset(1, 1)] |= 0x10u;
        deferred_raw[deferred_dungeon.level_offsets[1] +
                     real_format_square_offset(target_x, target_y)] =
            (uint8_t)((5u << 5) | 0x08u | 0x10u);
        test_put_le16(deferred_raw, 76, 0u);
        test_put_le16(deferred_raw, 78, 0u);
        test_put_le16(deferred_raw, 80, 0u);
        test_put_le16(deferred_raw, 82, 0u);
        test_put_le16(deferred_raw, 84,
                      (uint16_t)(target_x == 0 ? 1u : 0u));
        test_put_le16(deferred_raw, 86,
                      (uint16_t)(1u + (target_x == 0 ? 1u : 0u)));
        test_put_le16(deferred_raw, 120,
                      target_precedes_group ? teleporter_thing : group_thing);
        test_put_le16(deferred_raw, 122,
                      target_precedes_group ? group_thing : teleporter_thing);
        test_put_le16(deferred_raw, 124, 0xffffu);
        test_put_le16(deferred_raw, 128, 0xfffeu);
        deferred_raw[132] = 2u;
        deferred_raw[133] = 0xffu;
        test_put_le16(deferred_raw, 134, 40u);
        test_put_le16(deferred_raw, 142, 5u);
        test_put_le16(deferred_raw, 144, 0xfffeu);
        test_put_le16(deferred_raw, 146, 0x2042u);
        test_put_le16(deferred_raw, 148, (uint16_t)(2u | (2u << 5)));
        memset(&deferred_event, 0, sizeof(deferred_event));
        deferred_event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        deferred_event.map_time = DM1_MAP_TIME_MAKE(
            1, deferred_profile.game_time);
        deferred_event.b_mapX = 1;
        deferred_event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(
                  &deferred_profile, &deferred_event) >= 0 &&
                  csb_v1_runtime_tick_v1(&deferred_profile) == 1,
              "off-party C37 transfers a party-square collision to C60/C61");
        CHECK(count_queued_event_type(
                  &deferred_profile, DM1_EVENT_MOVE_GROUP_SILENT) == 1,
              "deferred destination has one C60 owner");
        CHECK(count_queued_event_type(
                  &deferred_profile,
                  DM1_EVENT_UPDATE_BEHAVIOR_GROUP) == 0,
              "deferred destination removes stale off-party C37");
        CHECK(deferred_profile.active_group_state_count == 0u,
              "deferred destination does not create active-group state early");
        CHECK(csb_v1_dungeon_get_first_thing(
                  &deferred_dungeon, 1, target_x, target_y) ==
                  teleporter_thing,
              "deferred C60 unlinks the C04 from its teleporter square");
    }
}

static void test_csb_f0207_damage_direction_byte_boundary(void)
{
    CSB_V1_Champion champion;
    memset(&champion, 0, sizeof(champion));
    csb_v1_runtime_f0207_record_damage_direction_pc34_compat(&champion, 255u, 0);
    CHECK(champion.MaximumDamageReceived == 255u &&
          champion.DirectionMaximumDamageReceived == 2u,
          "F0207 stores 255 and the opposite primary direction");
    csb_v1_runtime_f0207_record_damage_direction_pc34_compat(&champion, 255u, 1);
    CHECK(champion.MaximumDamageReceived == 255u &&
          champion.DirectionMaximumDamageReceived == 2u,
          "F0207 equal byte damage preserves the previous direction");
    csb_v1_runtime_f0207_record_damage_direction_pc34_compat(&champion, 256u, 1);
    CHECK(champion.MaximumDamageReceived == 0u &&
          champion.DirectionMaximumDamageReceived == 3u,
          "F0207 compares 256 before truncating the source byte");
    csb_v1_runtime_f0207_record_damage_direction_pc34_compat(&champion, 1u, 2);
    CHECK(champion.MaximumDamageReceived == 1u &&
          champion.DirectionMaximumDamageReceived == 0u,
          "F0207 accepts the next hit after byte wrap");
}

static void test_csb_f0390_champion_damage_directions(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_Champion *c;
    int i;
    memset(&profile, 0, sizeof(profile));
    profile.party_state_valid = 1;
    profile.party_state.ChampionCount = 4;
    profile.leader_index = 0;
    c = profile.party_state.Champions;
    for (i = 0; i < 4; ++i) {
        c[i].Direction = 0;
        c[i].DirectionMaximumDamageReceived = 2;
        c[i].MaximumDamageReceived = (uint16_t)(10 + i);
    }
    /* A dead champion is not excluded by MENU.C F0390's direction pass. */
    c[2].CurrentHealth = 0;
    c[3].Direction = 2;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 1, 2) == 1 &&
          (c[1].Attributes & 0x8000u) && c[0].MaximumDamageReceived == 10 &&
          c[2].Direction == 0,
          "F0390 candidate clears acting selection and preserves maxima");
    c[1].Attributes = 0;
    profile.csbwin_party_sleeping = 1;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 0, 0) == 0 && c[2].MaximumDamageReceived == 12 &&
          c[2].Direction == 0,
          "F0390 resting without acting preserves maxima and directions");
    profile.csbwin_party_sleeping = 0;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 0, 2) == 0 &&
          c[0].Direction == 0 && c[1].Direction == 0 && c[2].Direction == 2 &&
          (c[2].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) &&
          !(c[3].Attributes & CSB_V1_CHAMPION_ATTRIBUTE_ICON) &&
          c[0].MaximumDamageReceived == 0 && c[1].MaximumDamageReceived == 0 &&
          c[2].MaximumDamageReceived == 0 && c[3].MaximumDamageReceived == 0,
          "F0390 consumes all maxima and turns only eligible changed directions");
    c[2].Direction = 0;
    c[2].MaximumDamageReceived = 17;
    profile.game_over = 1;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 1, 2) == 0 && !(c[1].Attributes & 0x8000u) &&
          c[2].MaximumDamageReceived == 17 && c[2].Direction == 0,
          "F0390 does not run after game over");
    profile.game_over = 0;
    profile.victory = 1;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 0, 0) == 0 && c[2].MaximumDamageReceived == 17 &&
          c[2].Direction == 0, "F0390 does not run after victory");
    profile.victory = 0;
    profile.party_state.ChampionCount = 0;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 1, 2) == 0 && !(c[1].Attributes & 0x8000u),
          "F0390 empty party returns before clearing the acting champion");
    profile.party_state.ChampionCount = CSB_V1_MAX_CHAMPIONS + 1;
    CHECK(csb_v1_runtime_f0390_refresh_champion_directions_pc34_compat(
              &profile, 0, 0) == 0,
          "F0390 rejects an out-of-range champion count");
}

static void test_native_scent_word_bit_order(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    const CSB_V1_VariantId variants[3] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_AMIGA35_EN,
        CSB_V1_VARIANT_FMTOWNS_EN
    };
    unsigned i;
    for (i = 0u; i < 3u; ++i) {
        uint16_t expected = i < 2u
            ? (uint16_t)((17u << 11) | (9u << 6) | 4u)
            : (uint16_t)(17u | (9u << 5) | (4u << 10));
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = variants[i];
        memset(&party, 0, sizeof(party));
        party.ScentStateValid = 1u;
        party.ScentCount = 1u;
        party.LastScentIndex = 1u;
        party.ScentWords[0] = expected;
        party.ScentStrengths[0] = 24u;
        csb_v1_runtime_restore_native_party_scents(&profile, &party);
        CHECK(profile.pc34_party_scents.count == 1u &&
              profile.pc34_party_scents.entries[0].mapX == 17u &&
              profile.pc34_party_scents.entries[0].mapY == 9u &&
              profile.pc34_party_scents.entries[0].mapIndex == 4u &&
              profile.pc34_party_scents.entries[0].strength == 24u,
              "native scent words decode with variant-specific bit order");
        memset(&party, 0, sizeof(party));
        csb_v1_runtime_export_native_party_scents(&profile, &party);
        CHECK(party.ScentWords[0] == expected && party.ScentStrengths[0] == 24u,
              "native scent words retain variant-specific source bits");
        csb_v1_runtime_cleanup(&profile);
    }
}

static void test_f0224_c24_native_lifecycle(void)
{
    printf("\n-- CSB F0224/C24 native Fluxcage lifecycle --\n");
    for (int endian = 0; endian < 2; ++endian) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[160];
        uint16_t first, second;
        memset(&dungeon, 0, sizeof(dungeon));
        memset(raw, 0, sizeof(raw));
        dungeon.level_count = 1;
        dungeon.level_widths[0] = 5;
        dungeon.level_heights[0] = 5;
        dungeon.level_offsets[0] = 0;
        dungeon.square_bytes = 1;
        dungeon.raw_data = raw;
        dungeon.raw_size = sizeof(raw);
        dungeon.square_first_thing_base = 72;
        dungeon.square_first_thing_count = 4;
        dungeon.thing_data_bases[15] = 96;
        dungeon.thing_type_counts[15] = 4;
        for (int i = 0; i < 25; ++i) raw[i] = 1u << 5;
        for (int i = 0; i < 4; ++i) {
            test_put_le16(raw, 72 + i * 2, 0xffffu);
            test_put_le16(raw, 96 + i * 4, 0xffffu);
        }
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = endian ? CSB_V1_VARIANT_ST20_EN : CSB_V1_VARIANT_FMTOWNS_EN;
        profile.dungeon_handle = &dungeon;
        profile.game_time = 12;
        raw[1 * 5 + 1] = 0;
        raw[1 * 5 + 2] = 3u << 5;
        CHECK(!csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 1, 1) &&
              !csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 1, 2) &&
              !csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, -1, 0),
              "F0224 rejects walls, stairs and out-of-map targets");
        CHECK(csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 2, 2),
              "F0224 allocates and links C15");
        first = (uint16_t)csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2);
        CHECK(first == (15u << 10) && raw[98] == 50 && raw[99] == 0,
              "F0224 creates the source cell-zero C050 record");
        CHECK(profile.timeline_queue.eventCount == 1 &&
              profile.timeline_queue.events[profile.timeline_queue.timeline[0]].type == DM1_EVENT_REMOVE_FLUXCAGE &&
              DM1_MAP_TIME_TIME(profile.timeline_queue.events[profile.timeline_queue.timeline[0]].map_time) == 112,
              "C24 owns the exact thing at G0313+100");
        (void)csb_v1_runtime_tick_v1(&profile);
        CHECK(csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 2, 2),
              "second cage may share a square");
        second = (uint16_t)((15u << 10) | 1u);
        for (int i = 0; i < 99; ++i) (void)csb_v1_runtime_tick_v1(&profile);
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) == first,
              "C24 does not expire before its source tick");
        (void)csb_v1_runtime_tick_v1(&profile);
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) == second &&
              test_get_le16(raw, 96) == 0xffffu,
              "first C24 frees only its own C15");
        (void)csb_v1_runtime_tick_v1(&profile);
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 0, 2, 2) == -1 &&
              !(raw[2 * 5 + 2] & 0x10u) && test_get_le16(raw, 96 + 4) == 0xffffu &&
              test_get_le16(raw, 72) == 0xffffu,
              "last C24 removes the square slot and frees the C15");
        CHECK(csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 3, 3),
              "freed C15 and square slot can be reused");
    }
}

static void test_f0224_c29_chaos_reaction(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[176];
    int reactions = 0;
    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = 5;
    dungeon.level_heights[0] = 5;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 72;
    dungeon.square_first_thing_count = 8;
    dungeon.thing_data_bases[15] = 128;
    dungeon.thing_type_counts[15] = 4;
    dungeon.thing_data_bases[4] = 112;
    dungeon.thing_type_counts[4] = 1;
    for (int i = 0; i < 25; ++i) raw[i] = 1u << 5;
    for (int i = 0; i < 8; ++i) test_put_le16(raw, 72 + 2 * i, 0xffffu);
    for (int i = 0; i < 4; ++i) test_put_le16(raw, 128 + 4 * i, 0xffffu);
    raw[2 * 5 + 2] |= 0x10u;
    test_put_le16(raw, 72, 4u << 10);
    test_put_le16(raw, 60 + 3 * 2, 1);
    test_put_le16(raw, 60 + 4 * 2, 1);
    test_put_le16(raw, 112, 0xfffeu);
    raw[116] = 23; /* C23 Lord Chaos */
    csb_v1_runtime_init(&profile, NULL);
    profile.variant_id = CSB_V1_VARIANT_ST20_EN;
    profile.dungeon_handle = &dungeon;
    profile.game_time = 50;
    seed_test_active_group_target(&profile, 4u << 10, 2, 2, 2, 2, 0);
    profile.active_group_state[0].last_move_time = 50;
    CHECK(csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 2, 1) &&
          csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 1, 2) &&
          csb_v1_runtime_action_fluxcage_f0224_pc34(&profile, 0, 3, 2),
          "three native cages surround Lord Chaos");
    for (int i = 0; i < profile.timeline_queue.eventCount; ++i) {
        const struct DM1_Event_V1 *e =
            &profile.timeline_queue.events[profile.timeline_queue.timeline[i]];
        if (e->type == DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
            e->b_mapX == 2 && e->b_mapY == 2 && e->priority == 243 &&
            DM1_MAP_TIME_TIME(e->map_time) == 53) ++reactions;
    }
    CHECK(reactions == 1, "F0224 requests source-timed C29 only on the third cage");
}

/* F0225 picks east first with seed 6; F0267 moves the native C04,
 * then F0180 clears the unusable behavior and schedules C37 at +1. */
static void test_csb_f0225_chaos_square(uint8_t target_square, int sensor_type)
{
    static uint32_t quiet_requests;
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData *d = calloc(1, sizeof(*d));
    uint8_t *raw = malloc(128);
    int events = 0, i;
    if (!d || !raw) { free(d); free(raw); CHECK(0, "allocate Chaos fixture"); return; }
    make_real_format_square_event_dungeon(d, raw, 128);
    d->square_first_thing_base = 66; d->square_first_thing_count = 2;
    d->thing_data_bases[4] = 70; d->thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = 0x30;
    raw[real_format_square_offset(0, 1)] = 0;
    raw[real_format_square_offset(1, 0)] = 0;
    raw[real_format_square_offset(1, 2)] = 0;
    raw[real_format_square_offset(2, 1)] = target_square;
    if ((target_square >> 5) == 4) {
        d->square_first_thing_count = 3;
        d->thing_data_bases[0] = 100;
        d->thing_type_counts[0] = 1;
        test_put_le16(raw, 100, 0xfffe); /* C00 door */
        test_put_le16(raw, 68, 0x0000); /* destination C00 */
    }
    if (target_square == 0x30) {
        d->square_first_thing_count = 3;
        d->thing_data_bases[3] = 100; d->thing_type_counts[3] = 1;
        test_put_le16(raw, 68, 0x0c00);
        test_put_le16(raw, 100, 0xfffe);
        test_put_le16(raw, 102, sensor_type < 0 ? DM1_SENSOR_FLOOR_CREATURE : (uint16_t)sensor_type);
        test_put_le16(raw, 104, (1 << 2) | (DM1_EFFECT_HOLD << 3) | (3 << 7));
        if (sensor_type == -1) test_put_le16(raw, 104,
            (1 << 6) | (1 << 2) | (DM1_EFFECT_HOLD << 3) | (3 << 7));
        if (sensor_type == -2) test_put_le16(raw, 104, 1 << 11); /* unsupported local */
        if (sensor_type == -3) {
            test_put_le16(raw, 104, (1 << 11) | (1 << 2) |
                (DM1_EFFECT_HOLD << 3) | (3 << 7));
            test_put_le16(raw, 106, 10 << 4); /* C10 local Steal XP */
        }
        if (sensor_type != -3)
            test_put_le16(raw, 106, 1 << 6); /* door at (1,0) */
        raw[real_format_square_offset(1, 0)] = 0x80;
    }
    test_put_le16(raw, 60, 0); test_put_le16(raw, 62, 0); test_put_le16(raw, 64, 1);
    test_put_le16(raw, 66, 0x1000);
    if ((target_square >> 5) != 4 && target_square != 0x30) test_put_le16(raw, 68, 0xffff);
    test_put_le16(raw, 70, 0xfffe); raw[74] = 23; raw[75] = 0xff;
    test_put_le16(raw, 84, 0x0207);
    csb_v1_dungeon_set_current(d);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = d; p.party_state_valid = 1;
    p.champion_count = p.party_state.ChampionCount = 1;
    p.party_x = 0; p.party_y = 1; p.party_dir = 1; p.game_time = 100;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.csbwin_last_monster_attack_time = 0;
    p.csbwin_random_seed_valid = 1; p.csbwin_random_seed = 6;
    if (sensor_type == -2) {
        CHECK(csb_v1_runtime_fuse_pc34(&p, 0) == -1 &&
              p.csbwin_random_seed == 6 && p.explosions.count == 0 &&
              csb_v1_dungeon_get_first_thing(d, 0, 1, 1) == 0x1000 &&
              csb_v1_dungeon_get_first_thing(d, 0, 2, 1) == 0x0c00,
              "F0225 leaves local sensor routes unpublished");
        p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p); csb_v1_dungeon_unload();
        return;
    }
    CHECK(csb_v1_runtime_fuse_pc34(&p, 0) == 1, "F0225 moves Chaos to the selected non-falling square");
    if ((target_square >> 5) == 4) {
        CHECK(csb_v1_dungeon_get_first_thing(d, 0, 2, 1) == 0 &&
              test_get_le16(raw, 100) == 0x1000 &&
              test_get_le16(raw, 70) == 0xfffe,
              "F0267 retains the C00 door before the relocated C04");
    } else if (target_square == 0x30) {
        int sensor_events = 0;
        CHECK(csb_v1_dungeon_get_first_thing(d, 0, 2, 1) == 0x0c00 &&
              test_get_le16(raw, 100) == 0x1000 &&
              test_get_le16(raw, 102) == 0,
              "F0276 links Chaos after the floor sensor and disables it");
        for (i = 0; i < p.timeline_queue.maxEvents; ++i) {
            const struct DM1_Event_V1 *e = &p.timeline_queue.events[i];
            if (e->type == DM1_EVENT_DOOR && e->b_mapX == 1 && e->b_mapY == 0 &&
                e->c_effect == DM1_EFFECT_SET && DM1_MAP_TIME_TIME(e->map_time) == 103)
                ++sensor_events;
        }
        if (sensor_type == -3)
            CHECK(sensor_events == 0, "F0272 local C10 does not queue a remote event");
        else
            CHECK(sensor_events == 1, "F0276 schedules the floor sensor HOLD set at its native delay");
    } else {
        CHECK(csb_v1_dungeon_get_first_thing(d, 0, 1, 1) < 0 &&
              csb_v1_dungeon_get_first_thing(d, 0, 2, 1) == 0x1000,
              "F0267 moves the native group chain");
    }
    CHECK(test_get_le16(raw, 84) == 0x0200 &&
          p.csbwin_random_seed == 0x63856519u && p.explosions.count == 1,
          "F0180 resets behavior, F0225 consumes one random and creates HNM");
    for (i = 0; i < p.timeline_queue.maxEvents; ++i)
        if (p.timeline_queue.events[i].type == DM1_EVENT_UPDATE_BEHAVIOR_GROUP &&
            DM1_MAP_TIME_TIME(p.timeline_queue.events[i].map_time) == 101 &&
            p.timeline_queue.events[i].priority == 243 &&
            p.timeline_queue.events[i].b_mapX == 2 &&
            p.timeline_queue.events[i].b_mapY == 1) ++events;
    CHECK(events == 1, "F0180 schedules destination C37 with source movement priority");
    if (sensor_type == DM1_SENSOR_FLOOR_CREATURE)
        quiet_requests = p.audio_runtime.totalRequests;
    if (sensor_type == -3)
        CHECK(p.party_state.Champions[0].SkillExperience[8] == 300 &&
              p.party_state.Champions[0].SkillExperience[1] == 300 &&
              p.party_state.Champions[0].SkillTemporaryExperience[8] == 37,
              "F0270 C10 immediately awards Steal and Ninja XP through F0304");
    if (sensor_type == -1)
        CHECK(p.audio_runtime.totalRequests == quiet_requests + 1,
              "F0276 requests one additional switch sound for an audible C007");
    p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p); csb_v1_dungeon_unload();
}

static void test_csb_f0225_endgame_guard(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData d;
    uint8_t raw[128];
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.square_first_thing_base = 66; d.square_first_thing_count = 2;
    d.thing_data_bases[4] = 70; d.thing_type_counts[4] = 1;
    raw[real_format_square_offset(1, 1)] = 0x30;
    raw[real_format_square_offset(0, 1)] = 0;
    raw[real_format_square_offset(2, 1)] = 0;
    raw[real_format_square_offset(1, 0)] = 0;
    raw[real_format_square_offset(1, 2)] = 0;
    test_put_le16(raw, 60, 0); test_put_le16(raw, 62, 0);
    test_put_le16(raw, 64, 1); test_put_le16(raw, 66, 0x1000);
    test_put_le16(raw, 70, 0xfffe); raw[74] = 23;
    csb_v1_runtime_init(&p, NULL); p.dungeon_handle = &d;
    p.party_state_valid = 1; p.party_state.ChampionCount = 1;
    p.party_state.Champions[0].CurrentHealth = 100;
    p.party_x = 0; p.party_y = 1; p.party_dir = 1;
    p.csbwin_random_seed_valid = 1; p.csbwin_random_seed = 6;
    CHECK(csb_v1_runtime_fuse_pc34(&p, 0) == -2 &&
          p.csbwin_random_seed == 6 && p.explosions.count == 0,
          "F0446 requirement leaves the native action unpublished");
    p.active_group_state_count = 1;
    p.active_group_state[0].valid = 1;
    p.active_group_state[0].group_thing = 0x1000;
    p.active_group_state[0].map_index = 0;
    p.active_group_state[0].map_x = 1; p.active_group_state[0].map_y = 1;
    CHECK(csb_v1_runtime_f0446_begin_fuse_pc34(&p, 0) &&
          p.explosions.count == 1 && p.csbwin_random_seed != 6 && p.game_time == 0,
          "F0446 commits the initial HNM and failed escape RNG before the first frame");
    p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p);
}

/* F0446 prepares the two ordered C50 lists and the source-owned group
 * parameters without ending the game or mutating the dungeon. */
static void test_csb_f0446_preparation(void)
{
    CSB_V1_DungeonData d;
    CSB_V1_RuntimeProfile p;
    CSB_V1_F0446PreparationPc34 plan;
    uint8_t raw[128], before[128];
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    d.square_first_thing_base = 66; d.square_first_thing_count = 2;
    d.thing_data_bases[4] = 70; d.thing_type_counts[4] = 1;
    d.thing_data_bases[15] = 96; d.thing_type_counts[15] = 2;
    raw[real_format_square_offset(0, 1)] = 0x30;
    raw[real_format_square_offset(1, 1)] = 0x30;
    test_put_le16(raw, 60, 0); test_put_le16(raw, 62, 1); test_put_le16(raw, 64, 2);
    test_put_le16(raw, 66, 0x3c00); test_put_le16(raw, 68, 0x1000);
    test_put_le16(raw, 70, 0x3c01); raw[74] = 23;
    test_put_le16(raw, 96, 0xfffe); test_put_le16(raw, 98, 50);
    test_put_le16(raw, 100, 0xfffe); test_put_le16(raw, 102, 50);
    csb_v1_runtime_init(&p, NULL); p.dungeon_handle = &d;
    p.party_x = 0; p.party_y = 1; p.party_dir = 1;
    memcpy(before, raw, sizeof(raw));
    CHECK(csb_v1_runtime_f0446_prepare_pc34(&p, &plan) == 1 &&
          plan.chaos_thing == 0x1000 && plan.chaos_x == 1 && plan.chaos_y == 1 &&
          plan.party_cage_count == 1 && plan.chaos_cage_count == 1 &&
          plan.fluxcages[0] == 0x3c00 && plan.fluxcages[1] == 0x3c01,
          "F0446 resolves the native Chaos and ordered party/Chaos fluxcages");
    CHECK(plan.chaos_health == 10000 && plan.chaos_cells == 0xff &&
          plan.chaos_directions == 3 && plan.magical_light == 200 &&
          plan.shield == 100 && plan.spell_shield == 100 && plan.fire_shield == 100 &&
          memcmp(raw, before, sizeof(raw)) == 0 && !p.victory,
          "F0446 preparation gives source parameters without mutating runtime or dungeon");
    CHECK(csb_v1_runtime_f0446_apply_group_pc34(&p) == 0 &&
          memcmp(raw, before, sizeof(raw)) == 0,
          "F0446 refuses missing active group without changing the map");
    p.active_group_state_count = 1;
    p.active_group_state[0].valid = 1;
    p.active_group_state[0].group_thing = 0x1000;
    p.active_group_state[0].map_index = 0;
    p.active_group_state[0].map_x = 1; p.active_group_state[0].map_y = 1;
    p.active_group_state[0].cells = 0x12; p.active_group_state[0].directions = 1;
    CHECK(csb_v1_runtime_f0446_apply_group_pc34(&p) == 1 &&
          test_get_le16(raw, 76) == 10000 &&
          p.active_group_state[0].cells == 0xff &&
          p.active_group_state[0].directions == 3,
          "F0446 initializes the live Chaos group from source values");
    CHECK(csb_v1_dungeon_get_first_thing(&d, 0, 0, 1) < 0 &&
          csb_v1_dungeon_get_first_thing(&d, 0, 1, 1) == 0x1000 &&
          test_get_le16(raw, 70) == 0xfffe &&
          test_get_le16(raw, 96) == 0xffff && test_get_le16(raw, 100) == 0xffff,
          "F0446 unlinks both native fluxcages while retaining the Chaos group");
    test_put_le16(raw, 70, 0x1000); /* cyclic group chain */
    CHECK(csb_v1_runtime_f0446_prepare_pc34(&p, &plan) == 0 &&
          plan.chaos_thing == 0 && plan.party_cage_count == 0,
          "F0446 rejects a cyclic native list without publishing a partial receipt");
    p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p);
}

/* F0189 removes other groups while retaining the source Chaos square.
 * Group records remain allocated but have zero health and Next=NONE. */
static void test_csb_f0446_cleanup(void)
{
    CSB_V1_DungeonData d;
    CSB_V1_RuntimeProfile p;
    uint8_t *raw = (uint8_t *)malloc(128);
    if (!raw) { CHECK(0, "F0446 fixture allocation"); return; }
    make_real_format_square_event_dungeon(&d, raw, 128);
    d.square_first_thing_base = 66; d.square_first_thing_count = 2;
    d.thing_data_bases[4] = 70; d.thing_type_counts[4] = 2;
    raw[real_format_square_offset(0, 1)] = 0x30;
    raw[real_format_square_offset(1, 1)] = 0x30;
    test_put_le16(raw, 60, 0); test_put_le16(raw, 62, 1); test_put_le16(raw, 64, 2);
    test_put_le16(raw, 66, 0x1000); test_put_le16(raw, 68, 0x1001);
    test_put_le16(raw, 70, 0xfffe); raw[74] = 23; test_put_le16(raw, 76, 10000);
    test_put_le16(raw, 86, 0xfffe); raw[90] = 1; test_put_le16(raw, 92, 80);
    csb_v1_runtime_init(&p, NULL); p.dungeon_handle = &d;
    p.active_group_state_count = 1; p.active_group_state[0].valid = 1;
    p.active_group_state[0].group_thing = 0x1001;
    p.active_group_state[0].map_index = 0;
    p.active_group_state[0].map_x = 1; p.active_group_state[0].map_y = 1;
    csb_v1_dungeon_unload();
    csb_v1_dungeon_set_current(&d);
    CHECK(csb_v1_runtime_f0446_type_pc34(&p, 0x1000, 25) && raw[74] == 25 &&
          csb_v1_runtime_f0446_type_pc34(&p, 0x1000, 26) && raw[74] == 26,
          "F0446 changes the retained native group to Lord Order and Grey Lord");
    CHECK(csb_v1_runtime_f0446_cleanup_pc34(&p, 0, 1) &&
          csb_v1_dungeon_get_first_thing(&d, 0, 0, 1) == 0x1000 &&
          csb_v1_dungeon_get_first_thing(&d, 0, 1, 1) < 0 &&
          test_get_le16(raw, 76) == 10000 && test_get_le16(raw, 92) == 0 &&
          test_get_le16(raw, 86) == 0xffff && !p.active_group_state[0].valid,
          "F0446 cleanup removes other groups and preserves the Chaos square");
    csb_v1_dungeon_unload();
    p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p);
}

/* F0445 dispatches before drawing; its sound flush and clock advance
 * happen only after the host acknowledges that draw. */
static void test_csb_f0446_frames(void)
{
    CSB_V1_DungeonData d;
    CSB_V1_RuntimeProfile p;
    struct DM1_Event_V1 event;
    uint8_t raw[128];
    make_real_format_square_event_dungeon(&d, raw, sizeof(raw));
    csb_v1_runtime_init(&p, NULL); p.dungeon_handle = &d;
    p.game_time = 63;
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_ENABLE_CHAMPION_ACTION;
    event.map_time = DM1_MAP_TIME_MAKE(0, 63);
    CHECK(csb_v1_runtime_add_timeline_event(&p, &event) >= 0,
          "F0445 fixture queues an already-due event");
    CHECK(csb_v1_runtime_f0446_begin_frame_pc34(&p) &&
          p.game_time == 63 && p.timeline_dispatch_count == 1,
          "F0445 dispatches due events before drawing without advancing time");
    CHECK(csb_v1_runtime_f0446_end_frame_pc34(&p) && p.game_time == 64 &&
          p.timeline_queue.gameTick == 64,
          "F0445 flushes and advances the source clock after drawing");
    CHECK(csb_v1_runtime_f0446_burst_pc34(&p, C000_EXPLOSION_FIREBALL, 55, 1, 1) &&
          p.explosions.count > 0,
          "F0446 creates a native fireball burst");
    p.victory = 1;
    CHECK(!csb_v1_runtime_f0446_begin_frame_pc34(&p) &&
          !csb_v1_runtime_f0446_end_frame_pc34(&p) && p.game_time == 64,
          "F0445 cannot advance an ended runtime");
    p.dungeon_handle = NULL; csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0377_fountain(void)
{
    static const int variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_ST21_EN,
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J,
        CSB_V1_VARIANT_AMIGA35_EN, CSB_V1_VARIANT_FMTOWNS_EN
    };
    size_t i;
    for (i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        uint8_t raw[160];
        uint32_t sounds;
        make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
        dungeon.thing_data_bases[THING_TYPE_POTION] = 82;
        dungeon.thing_type_counts[THING_TYPE_POTION] = 1;
        dungeon.thing_data_bases[THING_TYPE_JUNK] = 90;
        dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
        test_put_le16(raw, 82, THING_ENDOFLIST);
        test_put_le16(raw, 84, (20u << 8) | 160u);
        test_put_le16(raw, 90, THING_ENDOFLIST);
        test_put_le16(raw, 92, 1u);
        csb_v1_runtime_init(&profile, NULL);
        profile.variant_id = variants[i];
        profile.dungeon_handle = &dungeon;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.leader_index = 0;
        profile.party_state.LeaderHandThing = THING_NONE;
        profile.party_state.Champions[0].Water = 100;
        profile.party_state.Champions[0].Load = 1;
        sounds = profile.audio_runtime.totalRequests;
        if (i < 4) {
            CHECK(!csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                      profile.party_state.Champions[0].Water == 100 &&
                      profile.audio_runtime.totalRequests == sounds,
                  "F0377 Atari empty hand does not directly drink");
        } else {
            CHECK(csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                      profile.party_state.Champions[0].Water == 2048 &&
                      profile.audio_runtime.totalRequests == sounds + 1,
                  "F0377 MEDIA720 empty hand drinks and requests one swallow");
        }
        profile.party_state.LeaderHandThing = (uint16_t)(THING_TYPE_POTION << 10);
        sounds = profile.audio_runtime.totalRequests;
        CHECK(csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                  raw[84] == 160 && raw[85] == 15 &&
                  profile.party_state.Champions[0].Load == 3 &&
                  profile.audio_runtime.totalRequests == sounds,
              "F0377 fills the same empty flask, preserves power and updates load");
        profile.party_state.LeaderHandThing = (uint16_t)(THING_TYPE_JUNK << 10);
        profile.party_state.Champions[0].Load = 1;
        CHECK(csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                  raw[92] == 1 && raw[93] == 0xc0 &&
                  profile.party_state.Champions[0].Load == 7 &&
                  profile.audio_runtime.totalRequests == sounds,
              "F0377 fills a waterskin to three charges without a swallow");
        CHECK(csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                  raw[93] == 0xc0 &&
                  profile.party_state.Champions[0].Load == 7,
              "F0377 full waterskin does not gain weight twice");
        test_put_le16(raw, 84, (3u << 8) | 80u);
        profile.party_state.LeaderHandThing = (uint16_t)(THING_TYPE_POTION << 10);
        CHECK(!csb_v1_runtime_use_facing_fountain_pc34(&profile) &&
                  raw[84] == 80 && raw[85] == 3,
              "F0377 does not replace a nonempty potion");
    }
}


/* TIMELINE.C F0261 C72 subtracts the signed EVENT.B.Defense from
 * signed CHAMPION.ShieldDefense. Preserve the source word on underflow. */
static void test_csb_c72_signed_shield_expiry(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST20_EN, CSB_V1_VARIANT_FMTOWNS_EN
    };
    for (int v = 0; v < 2; ++v) {
        for (int negative = 0; negative < 2; ++negative) {
            CSB_V1_RuntimeProfile p;
            struct DM1_Event_V1 event;
            uint16_t defense = negative ? 0xfff0u : 16u;
            csb_v1_runtime_init(&p, NULL);
            p.variant_id = variants[v];
            p.party_state_valid = 1;
            p.party_state.ChampionCount = 1;
            p.party_state.Champions[0].CurrentHealth = 100;
            p.party_state.Champions[0].ShieldStrength = 8;
            memset(&event, 0, sizeof(event));
            event.type = DM1_EVENT_CHAMPION_SHIELD;
            event.priority = 0;
            event.map_time = DM1_MAP_TIME_MAKE(0, p.game_time);
            event.b_mapX = (uint8_t)(v ? defense : defense >> 8);
            event.b_mapY = (uint8_t)(v ? defense >> 8 : defense);
            CHECK(dm1v1_event_add(&p.timeline_queue, &event) >= 0,
                  "C72 signed fixture schedules");
            csb_v1_runtime_tick_v1(&p);
            CHECK(p.party_state.Champions[0].ShieldStrength ==
                      (negative ? 24u : 0xfff8u),
                  "C72 subtracts signed defense with source word semantics");
            CHECK(p.party_state.Champions[0].Attributes & 0x1000u,
                  "C72 refreshes champion status");
        }
    }
}

static void test_csb_f0207_attack_any_champion(void)
{
    CSB_V1_RuntimeProfile p;
    unsigned seed;
    csb_v1_runtime_init(&p, NULL);
    p.party_state_valid = 1;
    p.party_state.ChampionCount = 4;
    for (int i = 0; i < 4; ++i) {
        p.party_state.Champions[i].CurrentHealth = 100;
        p.party_state.Champions[i].Cell = (uint8_t)(3 - i);
    }
    for (seed = 0; seed < 16; ++seed) {
        uint32_t next = seed * UINT32_C(0xbb40e62d) + UINT32_C(11);
        int start = (int)((next >> 8) & 3u);
        p.csbwin_random_seed_valid = 1;
        p.csbwin_random_seed = seed;
        CHECK(csb_v1_runtime_f0207_target_any_champion_pc34(&p) == start &&
              p.csbwin_random_seed == next,
              "F0207 attack-any selects the source random slot, independent of cells");
        p.party_state.Champions[start].CurrentHealth = 0;
        p.csbwin_random_seed = seed;
        CHECK(csb_v1_runtime_f0207_target_any_champion_pc34(&p) == ((start + 1) & 3) &&
              p.csbwin_random_seed == next,
              "F0207 attack-any skips a dead slot without drawing again");
        p.party_state.Champions[start].CurrentHealth = 100;
    }
    for (int i = 0; i < 4; ++i) p.party_state.Champions[i].CurrentHealth = 0;
    CHECK(csb_v1_runtime_f0207_target_any_champion_pc34(&p) == -1,
          "F0207 attack-any returns no target when all champions are dead");
    p.csbwin_random_seed_valid = 0;
    CHECK(csb_v1_runtime_f0207_target_any_champion_pc34(&p) == -1,
          "F0207 attack-any fails closed without source RNG");
}

static int resolve_awake_click(void *user, int x, int y, int buttons,
                               struct Dm1V1QueuedCommandPc34Compat *out)
{
    CSB_V1_RuntimeProfile *p = user;
    if (p->csbwin_party_sleeping || x != 20 || y != 30 || buttons != 1) return 0;
    out->command = DM1_V1_COMMAND_TURN_LEFT;
    return 1;
}

static void test_f0314_wake_queue(void)
{
    CSB_V1_RuntimeProfile p;
    memset(&p, 0, sizeof(p));
    p.variant_id = CSB_V1_VARIANT_AMIGA31_MULTI;
    p.csbwin_party_sleeping = 1;
    p.input_command_queue.count = 3;
    p.input_command_queue.commands[0].command = DM1_V1_COMMAND_TURN_RIGHT;
    p.input_command_queue.commands[1].command = DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
    p.input_command_queue.commands[2].command = DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
    p.input_command_queue.pendingClickPresent = 1;
    p.input_command_queue.pendingClickX = 20;
    p.input_command_queue.pendingClickY = 30;
    p.input_command_queue.pendingClickButtons = 1;
    if (csb_v1_runtime_wake_f0314_pc34(&p, NULL, NULL) ||
        !p.csbwin_party_sleeping || p.input_command_queue.count != 3) {
        fprintf(stderr, "F0314 unresolved click changed state\n"); exit(1);
    }
    if (!csb_v1_runtime_wake_f0314_pc34(&p, resolve_awake_click, &p) ||
        p.csbwin_party_sleeping || p.input_command_queue.count != 2 ||
        p.input_command_queue.commands[0].command != DM1_V1_COMMAND_RELEASE_CHAMPION_ICON ||
        p.input_command_queue.commands[1].command != DM1_V1_COMMAND_TURN_LEFT ||
        p.input_command_queue.pendingClickPresent ||
        p.input_command_queue.pendingReplayCount != 1) {
        fprintf(stderr, "F0314 awake queue replay mismatch\n"); exit(1);
    }
    p.variant_id = CSB_V1_VARIANT_AMIGA35_MULTI;
    p.csbwin_party_sleeping = 1;
    p.input_command_queue.count = 1;
    p.input_command_queue.commands[0].command = DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
    if (!csb_v1_runtime_wake_f0314_pc34(&p, NULL, NULL) ||
        p.input_command_queue.count != 1 ||
        p.input_command_queue.commands[0].command != DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL) {
        fprintf(stderr, "F0314 Amiga 3.5 release lost\n"); exit(1);
    }
    /* MEDIA020 includes Atari F20E/F20J. Unlike MEDIA720, it resets
     * the command ring without resolving the pending desktop click. */
    for (int i = 0; i < 2; ++i) {
        memset(&p, 0, sizeof(p));
        p.variant_id = i ? CSB_V1_VARIANT_ST_F20J : CSB_V1_VARIANT_ST_F20E;
        p.csbwin_party_sleeping = 1;
        p.input_command_queue.count = 2;
        p.input_command_queue.commands[0].command = DM1_V1_COMMAND_RELEASE_CHAMPION_ICON;
        p.input_command_queue.commands[1].command = DM1_V1_COMMAND_STOP_PRESSING_EYE_MOUTH_WALL;
        p.input_command_queue.pendingClickPresent = 1;
        p.input_command_queue.pendingClickX = 20;
        p.input_command_queue.pendingClickY = 30;
        p.input_command_queue.pendingClickButtons = 1;
        CHECK(csb_v1_runtime_wake_f0314_pc34(&p, NULL, NULL) &&
                  !p.csbwin_party_sleeping && !p.input_command_queue.count &&
                  !p.input_command_queue.pendingClickPresent &&
                  !p.input_command_queue.pendingClickCommand,
              "F0314 Atari F20 resets input without pending-click replay");
    }
}

static void test_native_champion_panel_is_not_death(void)
{
    CSB_V1_Champion c;
    csb_v1_champion_init(&c);
    c.CurrentHealth = 42;
    c.MaximumHealth = 60;
    c.Attributes = 0x0800u;
    CHECK(!csb_v1_champion_is_dead(&c),
          "native PANEL redraw does not kill a living champion");
    CHECK(csb_v1_champion_kill(&c) == 0 &&
              c.CurrentHealth == 0 && (c.Attributes & 0x1800u) == 0x1800u &&
              csb_v1_champion_is_dead(&c),
          "F0319 kills by zeroing health and marking STATUS_BOX");
    CHECK(csb_v1_champion_resurrect(&c) == 0 &&
              c.CurrentHealth == 60 && (c.Attributes & 0x0800u) &&
              !csb_v1_champion_is_dead(&c),
          "F0283 revival preserves the native PANEL flag");
}

static void test_csb_f0329_cursor_throw_ownership_for_variant(int variant)
{
    CSB_V1_BootProfile *boot = calloc(1, sizeof(*boot));
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_RuntimeProfile *p;
    CSB_V1_Champion *c;
    uint16_t torch = THING_TYPE_WEAPON << 10;
    uint16_t keepsake = THING_TYPE_JUNK << 10;
    uint16_t restored = THING_NONE;
    int projectile = -1;
    if (!boot) { CHECK(0, "F0329 fixture allocation"); return; }
    p = &boot->runtime;
    make_c38_giggler_steal_fixture(p, &dungeon, raw, sizeof(raw), 0);
    p->variant_id = variant;
    dm1v1_event_queue_init(&p->timeline_queue, 0);
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 98;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 114;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    dungeon.map_difficulty[0] = 1;
    test_put_le16(raw, 98, THING_ENDOFLIST);
    test_put_le16(raw, 100, 0x8c02u); /* lit torch, charge 3 */
    test_put_le16(raw, 114, THING_ENDOFLIST);
    test_put_le16(raw, 116, 0);
    c = &p->party_state.Champions[0];
    for (int i = 0; i < CSB_V1_SLOT_COUNT; ++i) c->Slots[i] = THING_NONE;
    c->Load = 0;
    CHECK(csb_v1_runtime_set_inventory_slot_f0300_f0301_pc34(
              p, 0, CSB_V1_SLOT_ACTION_HAND, keepsake) &&
          csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(p, torch),
          "F0329 fixture has an equipped item and a held lit torch");
    p->acting_champion_ordinal = 1;
    p->dungeon_view_palette_index = 4;
    CHECK(csb_v1_runtime_throw_leader_hand_from_boot_profile_pc34(
              boot, 0, torch, 1, &restored, &projectile) && projectile >= 0,
          "F0329 launches the cursor object through the boot bridge");
    /* M11 also clears its cursor mirror after the successful bridge call. */
    CHECK(csb_v1_runtime_set_leader_hand_f0297_f0298_pc34(p, THING_NONE) &&
          c->Load == 1 && c->Slots[CSB_V1_SLOT_ACTION_HAND] == keepsake &&
          restored == keepsake && p->party_state.LeaderHandThing == THING_NONE,
          "F0329 removes cursor weight exactly once and restores C01");
    CHECK(p->audio_runtime.totalRequests == 1u &&
              ((variant == CSB_V1_VARIANT_ST21_EN &&
                p->audio_runtime.pendingSoundIndex == 16) ||
               (variant == CSB_V1_VARIANT_AMIGA31_EN &&
                p->audio_runtime.amigaPendingSoundIndex[0] == 13) ||
               (variant == CSB_V1_VARIANT_FMTOWNS_EN &&
                p->audio_runtime.fmtownsPendingVolume[13] > 0)),
          "F0328 requests edition-specific M563 once through the native audio owner");
    CHECK(test_get_le16(raw, 100) == 0x8c02u &&
          p->acting_champion_ordinal == 1 && p->dungeon_view_palette_index == 4,
          "F0329 does not unequip or extinguish the cursor object");
    p->dungeon_handle = NULL;
    csb_v1_runtime_cleanup(p);
    free(boot);
}

static void test_csb_f0329_cursor_throw_ownership(void)
{
    test_csb_f0329_cursor_throw_ownership_for_variant(CSB_V1_VARIANT_ST21_EN);
    test_csb_f0329_cursor_throw_ownership_for_variant(CSB_V1_VARIANT_AMIGA31_EN);
    test_csb_f0329_cursor_throw_ownership_for_variant(CSB_V1_VARIANT_FMTOWNS_EN);
}

static void test_csb_f0338_torch_icon_tiers(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_Champion *c;
    uint16_t torch = (uint16_t)(THING_TYPE_WEAPON << 10);
    uint16_t second = (uint16_t)(torch | 1u);
    make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 511);
    dm1v1_event_queue_init(&p.timeline_queue, 511);
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 98;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 2;
    dungeon.map_difficulty[0] = 1;
    test_put_le16(raw, 98, THING_ENDOFLIST);
    test_put_le16(raw, 100, 0x8c02u); /* lit, charge 3 -> 2, same icon */
    test_put_le16(raw, 102, THING_ENDOFLIST);
    test_put_le16(raw, 104, 0x8402u); /* lit, charge 1 -> 0, icon changes */
    c = &p.party_state.Champions[0];
    c->Slots[CSB_V1_SLOT_ACTION_HAND] = torch;
    c->Slots[CSB_V1_SLOT_READY_HAND] = second;
    c->Attributes = 0;
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          ((test_get_le16(raw, 100) >> 10) & 15u) == 2u &&
          ((test_get_le16(raw, 104) >> 10) & 15u) == 0u &&
          (c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX) &&
          !(c->Attributes & 0x8000u),
          "F0338 redraws the changed ready-hand icon without refreshing an unchanged action icon");
    p.game_time = 1023;
    c->Attributes = 0;
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          ((test_get_le16(raw, 100) >> 10) & 15u) == 1u &&
          !(c->Attributes & (CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX | 0x8000u)),
          "F0338 does not redraw unchanged torch icon tiers");
    p.game_time = 1535;
    c->Attributes = 0;
    CHECK(csb_v1_runtime_tick_v1(&p) == 1 &&
          ((test_get_le16(raw, 100) >> 10) & 15u) == 0u &&
          (c->Attributes & (CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX | 0x8000u)) ==
              (CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX | 0x8000u),
          "F0338 refreshes action and status when the torch icon changes");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

static void test_csb_f0284_compass_status_refresh(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[160];
    CSB_V1_Champion *c;
    uint16_t compass = (uint16_t)(THING_TYPE_JUNK << 10);
    make_c38_giggler_steal_fixture(&p, &dungeon, raw, sizeof(raw), 0);
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 114;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 1;
    test_put_le16(raw, 114, THING_ENDOFLIST);
    test_put_le16(raw, 116, 0u); /* C000 compass */
    p.party_dir = 0;
    c = &p.party_state.Champions[0];
    c->Slots[CSB_V1_SLOT_READY_HAND] = compass;
    c->Attributes = 0;
    CHECK(csb_v1_runtime_object_icon_index(&p, compass) == 0 &&
          csb_v1_runtime_rotate_party(&p, 1) == 0 &&
          csb_v1_runtime_object_icon_index(&p, compass) == 1 &&
          (c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX),
          "F0284 refreshes the held compass after the party turns");
    c->Attributes = 0;
    CHECK(csb_v1_runtime_rotate_party(&p, 1) == 0 &&
          !(c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX),
          "F0284 does not redraw on an unchanged direction");
    c->Slots[CSB_V1_SLOT_READY_HAND] = THING_NONE;
    CHECK(csb_v1_runtime_rotate_party(&p, 2) == 0 &&
          !(c->Attributes & CSB_V1_CHAMPION_ATTRIBUTE_STATUS_BOX),
          "F0284 does not redraw status without a held compass");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

/* F0276 C004 jumps past the effect for a party, even with HOLD or
 * Revert set. The party's F0032 object type is C0xFFFF_ICON_NONE. */
static void test_input_floor_object_sensor_ignores_party(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    CSB_V1_PartyState party;
    struct Dm1V1InputCommandQueuePc34Compat queue;
    CSB_V1_InputCommandRuntimeResult result;
    uint8_t raw[128];
    make_real_format_sensor_dungeon(
        &dungeon, raw, sizeof(raw), 0, 1, (uint8_t)(1u << 5),
        (uint16_t)((8u << 7) | 4u),
        (uint16_t)((DM1_EFFECT_HOLD << 3) | (1u << 5) | (1u << 6)),
        make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    seed_two_champion_party(&party);
    party.ChampionCount = 1;
    party.PartyDirection = CSB_V1_DIR_SOUTH;
    CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
          "C004 fixture party enters runtime");
    profile.party_x = 0;
    profile.party_y = 0;
    profile.party_dir = CSB_V1_DIR_SOUTH;
    DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
    CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
              &queue, (struct Dm1V1InputEventPc34Compat){
                  DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
          "C004 fixture queues movement");
    CHECK(csb_v1_runtime_process_input_queue(
              &profile, &queue, 0, 0, 0, &result) == 1 &&
          result.movement_step_applied, "C004 fixture moves onto sensor");
    CHECK(result.sensor_trigger_count == 0 && result.sensor_event_count == 0 &&
          result.sensor_audible_count == 0 && profile.timeline_queue.eventCount == 0,
          "C004 ignores party before HOLD, revert and sound");
}

static void test_wall_f0272_remote_flags(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];

    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
        0, 1, (uint16_t)((DM1_EFFECT_SET << 3) | 4u | 64u | (3u << 7)),
        make_sensor_target(1, 0, 2));
    raw[real_format_square_offset(1, 0)] = (uint8_t)((4u << 5) | 4u);
    test_put_le16(raw, 66, (uint16_t)(3u << 10));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click(&profile, 0, 0, 0, -1) == 1,
          "F0275 wall click triggers");
    CHECK((test_get_le16(raw, 70) & 0x7fu) == 0,
          "F0272 disables a one-shot wall sensor");
    CHECK(profile.audio_runtime.totalRequests == 1,
          "F0275 requests the audible switch sound");
    CHECK(profile.timeline_queue.eventCount == 1 &&
          DM1_MAP_TIME_TIME(profile.timeline_queue.events[0].map_time) == 3,
          "F0272 schedules the wall sensor remote effect after its value delay");
    CHECK(csb_v1_runtime_trigger_wall_ornament_click(&profile, 0, 0, 0, -1) == 0 &&
          profile.timeline_queue.eventCount == 1,
          "F0272 one-shot wall sensor cannot trigger again");

    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
        0, 1, (uint16_t)((DM1_EFFECT_SET << 3) | 0x0800u), 0);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click(&profile, 0, 0, 0, -1) == 1 &&
          profile.timeline_queue.eventCount == 0,
          "F0272 local wall effect does not schedule a remote event");
}

static void test_f0276_object_local_rotation(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];
    int wall;

    for (wall = 0; wall <= 1; ++wall) {
        uint16_t first = (uint16_t)((2u << 14) | (3u << 10));
        uint16_t second = (uint16_t)(((wall ? 2u : 3u) << 14) |
                                     (3u << 10) | 4u);
        int dropped;
        make_real_format_c011_rotation_dungeon(&dungeon, raw, sizeof(raw));
        raw[real_format_square_offset(0, 0)] = (uint8_t)(0x10u | (wall ? 0u : 0x20u));
        test_put_le16(raw, 66, first);
        test_put_le16(raw, 68, second);
        test_put_le16(raw, 70, 1u);
        test_put_le16(raw, 72, (uint16_t)((DM1_EFFECT_SET << 3) | 0x0800u));
        test_put_le16(raw, 74, (uint16_t)(DM1_EFFECT_TOGGLE << 4));
        test_put_le16(raw, 102, 0);
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.leader_index = 0;
        profile.party_state.LeaderHandThing = (uint16_t)(5u << 10);
        profile.party_x = 0;
        profile.party_y = 1;
        profile.party_dir = 0;
        dropped = wall ? csb_v1_runtime_drop_leader_hand_into_alcove_pc34(&profile, 0)
                       : csb_v1_runtime_drop_leader_hand_for_view_cell_pc34(&profile, 2);
        CHECK(dropped, "F0276 fixture drops an object");
        CHECK(test_get_le16(raw, 66) == second,
              "F0271 rotates matching wall cell or all floor sensors");
        CHECK(profile.timeline_queue.eventCount == 0,
              "F0276 local rotation does not schedule a remote event");
    }
}

static void test_f0276_group_local_rotation(void)
{
    CSB_V1_RuntimeProfile profile;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    struct DM1_Event_V1 event;
    uint16_t first = (uint16_t)((2u << 14) | (3u << 10));
    uint16_t second = (uint16_t)((3u << 14) | (3u << 10) | 1u);

    setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 2;
    dungeon.square_first_thing_count = 2;
    /* The seeded F0209 direction is north from map 1 (1,1). */
    raw[9 + real_format_square_offset(1, 0)] = (uint8_t)((1u << 5) | 0x10u);
    test_put_le16(raw, 120, first);
    test_put_le16(raw, 122, (uint16_t)(4u << 10));
    test_put_le16(raw, 160, second);
    test_put_le16(raw, 162, 1u); /* C001 floor sensor */
    test_put_le16(raw, 164, (uint16_t)((DM1_EFFECT_SET << 3) | 0x0800u));
    test_put_le16(raw, 166, (uint16_t)(DM1_EFFECT_TOGGLE << 4));
    test_put_le16(raw, 168, THING_ENDOFLIST);
    test_put_le16(raw, 170, 0u); /* Disabled companion in a different cell. */
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
    event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
    event.b_mapX = 1;
    event.b_mapY = 1;
    CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
          "F0276 group fixture queues behavior");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
          "F0276 group fixture dispatches behavior");
    CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 1, 1, 0) == second,
          "F0271 rotates all floor sensors after group arrival");
    CHECK(profile.timeline_queue.eventCount == 1,
          "F0276 group local rotation does not enqueue a remote effect");
}

static void test_f0276_group_floor_object_occupancy(void)
{
    int object_present;
    for (object_present = 0; object_present <= 1; ++object_present) {
        CSB_V1_RuntimeProfile profile;
        CSB_V1_DungeonData dungeon;
        uint8_t raw[256];
        struct DM1_Event_V1 event;
        uint16_t sensor = (uint16_t)(3u << 10);
        setup_offparty_group_fixture(&profile, &dungeon, raw, sizeof(raw));
        dungeon.thing_data_bases[3] = 160;
        dungeon.thing_type_counts[3] = 1;
        dungeon.thing_data_bases[5] = 200;
        dungeon.thing_type_counts[5] = 1;
        dungeon.square_first_thing_count = 2;
        raw[9 + real_format_square_offset(1, 0)] = (uint8_t)((1u << 5) | 0x10u);
        test_put_le16(raw, 120, sensor);
        test_put_le16(raw, 122, (uint16_t)(4u << 10));
        test_put_le16(raw, 160, object_present ? (uint16_t)(5u << 10) : THING_ENDOFLIST);
        test_put_le16(raw, 162, 1u);
        test_put_le16(raw, 164, (uint16_t)((DM1_EFFECT_SET << 3) | 4u | 0x0800u));
        test_put_le16(raw, 166, 0u);
        test_put_le16(raw, 200, THING_ENDOFLIST);
        test_put_le16(raw, 202, 8u);
        memset(&event, 0, sizeof(event));
        event.type = DM1_EVENT_UPDATE_BEHAVIOR_GROUP;
        event.map_time = DM1_MAP_TIME_MAKE(1, profile.game_time);
        event.b_mapX = 1;
        event.b_mapY = 1;
        CHECK(csb_v1_runtime_add_timeline_event(&profile, &event) >= 0,
              "F0276 group occupancy fixture queues behavior");
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1,
              "F0276 group occupancy fixture dispatches behavior");
        /* MOVESENS.C F0276:1666-1669 skips C001 if an object is present. */
        CHECK((test_get_le16(raw, 162) & 0x7fu) == (object_present ? 1u : 0u),
              "F0276 C001 group arrival respects existing floor objects");
        CHECK(csb_v1_dungeon_get_first_thing(&dungeon, 1, 1, 1) == THING_ENDOFLIST,
              "F0276 group leaves the source square");
    }
}

static void test_f0276_floor_object_party_occupancy(void)
{
    int on_party;
    for (on_party = 0; on_party <= 1; ++on_party) {
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        uint8_t raw[256];
        make_real_format_c011_rotation_dungeon(&dungeon, raw, sizeof(raw));
        raw[real_format_square_offset(0, 0)] = 0x30u;
        test_put_le16(raw, 68, THING_ENDOFLIST);
        test_put_le16(raw, 70, 1u);
        test_put_le16(raw, 72, (uint16_t)((DM1_EFFECT_SET << 3) | 4u | 0x0800u));
        test_put_le16(raw, 74, 0u);
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        profile.party_state_valid = 1;
        profile.party_state.ChampionCount = 1;
        profile.leader_index = 0;
        profile.party_state.LeaderHandThing = (uint16_t)(5u << 10);
        profile.party_x = 0;
        profile.party_y = on_party ? 0 : 1;
        profile.party_dir = 0;
        CHECK(csb_v1_runtime_drop_leader_hand_for_view_cell_pc34(
                  &profile, on_party ? 0 : 2),
              "F0276 fixture drops an object onto the floor");
        /* MOVESENS.C F0267:806,896 and F0276:1666-1669. */
        CHECK((test_get_le16(raw, 70) & 0x7fu) == (on_party ? 1u : 0u),
              "F0276 C001 object arrival respects party occupancy");
    }
}

static void test_f0274_chest_possession_sensor(void)
{
    int held;
    for (held = 0; held <= 1; ++held) {
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        CSB_V1_PartyState party;
        CSB_V1_InputCommandRuntimeResult result;
        struct Dm1V1InputCommandQueuePc34Compat queue;
        uint8_t raw[256];
        uint16_t chest = (uint16_t)(9u << 10);
        uint16_t junk = (uint16_t)(10u << 10);
        int slot;
        make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 1,
            (uint8_t)(1u << 5), (uint16_t)((8u << 7) | 8u),
            (uint16_t)((DM1_EFFECT_SET << 3) | 4u | 0x0800u), 0u);
        dungeon.thing_data_bases[9] = 160;
        dungeon.thing_type_counts[9] = 1;
        dungeon.thing_data_bases[10] = 180;
        dungeon.thing_type_counts[10] = 1;
        test_put_le16(raw, 160, THING_ENDOFLIST);
        test_put_le16(raw, 162, junk);
        test_put_le16(raw, 164, 0u); /* C144 closed chest. */
        test_put_le16(raw, 180, THING_ENDOFLIST);
        test_put_le16(raw, 182, 1u); /* C08 object type. */
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        seed_two_champion_party(&party);
        party.ChampionCount = 1;
        party.Champions[0].CurrentHealth = 100;
        for (slot = 0; slot < CSB_V1_SLOT_COUNT; ++slot)
            party.Champions[0].Slots[slot] = THING_NONE;
        party.LeaderHandThing = held ? chest : THING_NONE;
        if (!held) party.Champions[0].Slots[0] = chest;
        CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
              "F0274 chest fixture imports party");
        profile.party_x = 0;
        profile.party_y = 0;
        profile.party_dir = CSB_V1_DIR_SOUTH;
        CHECK(csb_v1_runtime_f0274_is_object_in_party_possession_pc34(&profile, 8),
              "F0274 finds the C08 object inside the equipped or held C144 chest");
        DM1_V1_InputCommandQueue_InitPc34Compat(&queue);
        CHECK(DM1_V1_InputCommandQueue_EnqueueEventPc34Compat(
                  &queue, (struct Dm1V1InputEventPc34Compat){
                      DM1_V1_INPUT_KIND_KEY, 0xAB35, 0, 0, 0 }) == 1,
              "F0274 chest fixture queues movement");
        CHECK(csb_v1_runtime_process_input_queue(
                  &profile, &queue, 0, 0, 0, &result) == 1 &&
                  result.movement_step_applied,
              "F0274 chest fixture moves onto C008");
        CHECK(result.sensor_trigger_count == 1 && (test_get_le16(raw, 70) & 0x7fu) == 0,
              "F0276 C008 triggers for the object in a carried chest");
    }
}

/* CLIKVIEW.C F0377:25 passes M018_OPPOSITE(party direction) to
 * F0275. Original Amiga/F31 prison C001 switches occupy all four faces. */
static void test_f0377_front_wall_sensor_face(void)
{
    static const int dx[4] = { 0, 1, 0, -1 };
    static const int dy[4] = { -1, 0, 1, 0 };
    CSB_V1_DungeonData dungeon;
    CSB_V1_BootProfile boot;
    uint8_t raw[256];
    int direction;
    for (direction = 0; direction < 4; ++direction) {
        int face = (direction + 2) & 3;
        make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 1, 1, 0,
            1, (uint16_t)(DM1_EFFECT_SET << 3), make_sensor_target(2, 1, 0));
        test_put_le16(raw, 66, (uint16_t)((3u << 10) | ((unsigned)face << 14)));
        memset(&boot, 0, sizeof(boot));
        csb_v1_runtime_init(&boot.runtime, NULL);
        boot.runtime.dungeon_handle = &dungeon;
        boot.runtime.current_level = 0;
        boot.runtime.party_x = 1 - dx[direction];
        boot.runtime.party_y = 1 - dy[direction];
        boot.runtime.party_dir = direction;
        boot.runtime.party_state_valid = 1;
        boot.runtime.leader_index = 0;
        raw[real_format_square_offset(2, 1)] = (uint8_t)(4u << 5);
        csb_v1_dungeon_set_current(&dungeon);
        csb_v1_dungeon_set_current_level(0);
        CHECK(csb_v1_runtime_trigger_front_wall_ornament_click_from_boot_profile_pc34(
                  &boot, 0xffffu, NULL) == 1,
              "F0377 front wall passes opposite party direction to F0275");
        CHECK(boot.runtime.timeline_queue.eventCount == 1,
              "F0377 matching wall face queues its remote door event");
        dungeon.raw_data = NULL; /* The fixture owns its stack-backed bytes. */
        csb_v1_dungeon_set_current(NULL);
    }
}

static void test_f0275_wall_click_requires_leader(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    CSB_V1_PartyState party;
    uint8_t raw[256];
    int leader;

    for (leader = 0; leader <= 1; ++leader) {
        make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
            0, 1, (uint16_t)((DM1_EFFECT_SET << 3) | 4u | 0x0800u), 0u);
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        seed_two_champion_party(&party);
        party.ChampionCount = 1;
        party.Champions[0].CurrentHealth = 100;
        CHECK(csb_v1_runtime_set_party_state(&profile, &party) == 0,
              "F0275 fixture imports party");
        CHECK(csb_v1_runtime_set_leader(&profile, leader ? 0 : -1) == 0,
              "F0275 fixture sets leader selection");
        CHECK(csb_v1_runtime_trigger_wall_ornament_click_runtime_hand(
                  &profile, 0, 0, 0) == leader,
              "F0275 ordinary wall click requires a selected leader");
        CHECK((test_get_le16(raw, 70) & 0x7fu) == (leader ? 0u : 1u),
              "F0275 no-leader click leaves the sensor enabled");
    }
}

static void test_f0248_inactive_gate_without_remote_target(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];
    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
        0, (uint16_t)((0x20u << 7) | DM1_SENSOR_WALL_AND_OR_GATE),
        (uint16_t)(DM1_EFFECT_SET << 3), make_sensor_target(31, 0, 0));
    csb_v1_runtime_init(&profile, NULL);
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(&profile, DM1_EVENT_WALL, DM1_EFFECT_SET, 0, 0, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          (test_get_le16(raw, 70) >> 7) == 0x21u &&
          profile.timeline_queue.eventCount == 0,
          "F0248 updates an inactive gate without reading its unused remote target");
    profile.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&profile);
}

static void test_f0248_local_gate_without_remote_target(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];

    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
        0, (uint16_t)((0x10u << 7) | 5u),
        (uint16_t)((DM1_EFFECT_HOLD << 3) | 4u | 0x0800u),
        (uint16_t)(10u << 4)); /* Local steal XP, no remote coordinates. */
    dungeon.level_widths[0] = 2; /* Interpreting local value as X=2 is invalid. */
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(&profile, DM1_EVENT_WALL, DM1_EFFECT_SET, 0, 0, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "F0248 dispatches the wall event");
    /* TIMELINE.C F0248 updates the gate before F0272 handles its local effect. */
    CHECK((test_get_le16(raw, 70) >> 7) == 0x11u,
          "F0248 updates a local gate without a remote target square");
    CHECK((test_get_le16(raw, 70) & 0x7fu) == 0,
          "F0272 disables a triggered once-only local gate");
}

static void test_f0275_generator_exhaustion(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];
    uint16_t hand = THING_NONE;

    make_real_format_c012_generator_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.thing_type_counts[3] = 2;
    dungeon.thing_type_counts[5] = 0; /* F0166 cannot allocate a weapon. */
    test_put_le16(raw, 68, (uint16_t)((3u << 10) | 1u));
    test_put_le16(raw, 70, 0u); /* Disabled preceding sensor. */
    test_put_le16(raw, 76, THING_ENDOFLIST);
    test_put_le16(raw, 78, (uint16_t)((51u << 7) | DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE));
    test_put_le16(raw, 80, (uint16_t)((DM1_EFFECT_SET << 3) | 4u));
    test_put_le16(raw, 82, make_sensor_target(2, 0, 0));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    /* MOVESENS.C F0275 C012 calls F0270 before F0167 and F0272
     * afterward even when F0167 returns THING_NONE. */
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(&profile, 0, 0, 0, &hand) == 1,
          "F0275 exhausted generator still triggers");
    CHECK(hand == THING_NONE, "F0167 exhaustion leaves the leader hand empty");
    CHECK(test_get_le16(raw, 66) == (uint16_t)((3u << 10) | 1u),
          "F0271 rotates the generator after allocation failure");
    CHECK((test_get_le16(raw, 78) & 0x7fu) == 0 &&
          profile.timeline_queue.eventCount == 1,
          "F0272 disables the once-only generator and queues its remote effect");
}

static void test_f0247_launcher_cell_before_allocation(void)
{
    int cell;
    for (cell = 0; cell <= 1; ++cell) {
        CSB_V1_DungeonData dungeon;
        CSB_V1_RuntimeProfile profile;
        uint8_t raw[256];
        make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
            0, (uint16_t)((51u << 7) | DM1_SENSOR_WALL_SINGLE_PROJ_LAUNCHER_NEW_OBJ),
            4u, 0u);
        dungeon.thing_data_bases[5] = 100;
        dungeon.thing_type_counts[5] = 1;
        test_put_le16(raw, 100, THING_NONE); /* Free weapon record. */
        test_put_le16(raw, 102, 0u);
        csb_v1_runtime_init(&profile, NULL);
        profile.chaos_magic.magic_initialized = 1;
        profile.dungeon_handle = &dungeon;
        queue_square_cell_event(&profile, DM1_EVENT_WALL, DM1_EFFECT_SET, 0, 0, cell);
        CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "F0248 dispatches the launcher wall event");
        /* TIMELINE.C F0248:1312-1315 calls F0247 only for the event cell. */
        CHECK((test_get_le16(raw, 102) & 0x7fu) == (cell == 0 ? 27u : 0u),
              "F0247 allocates a weapon only for the matching sensor cell");
        CHECK((test_get_le16(raw, 70) & 0x7fu) == (cell == 0 ? 0u : 7u),
              "F0248 disables only the matching once-only launcher");
    }
}

static void test_f0165_boulder_generator_reclaims_junk(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[600];
    uint16_t hand = THING_NONE;
    int x;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 8;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 300;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_JUNK] = 400;
    dungeon.thing_type_counts[THING_TYPE_JUNK] = 4;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 440;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    raw[100 + 1 * 8 + 1] = 0x10u; /* Wall generator beside party. */
    raw[100 + 2 * 8] = (uint8_t)(6u << 5);
    raw[100 + 7 * 8 + 7] = 0x30u; /* Distant junk. */
    for (x = 2; x < 8; ++x) test_put_le16(raw, 60 + x * 2, 1u);
    test_put_le16(raw, 300, (uint16_t)(THING_TYPE_SENSOR << 10));
    test_put_le16(raw, 302, (uint16_t)(THING_TYPE_JUNK << 10));
    test_put_le16(raw, 400, THING_ENDOFLIST);
    test_put_le16(raw, 402, 29u);
    for (x = 1; x < 4; ++x) test_put_le16(raw, 400 + x * 4, THING_NONE);
    test_put_le16(raw, 440, THING_ENDOFLIST);
    test_put_le16(raw, 442, (uint16_t)((128u << 7) | DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE));
    test_put_le16(raw, 444, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 446, make_sensor_target(2, 0, 0));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = profile.party_y = 1;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(&profile, 1, 1, 0, &hand) == 1,
          "C012 boulder generator triggers");
    /* DUNGEON.C F0167 calls F0166 without the bones flag, then F0165
     * reclaims eligible distant junk when only the reserved slots are free. */
    CHECK(hand == (uint16_t)(THING_TYPE_JUNK << 10) && test_get_le16(raw, 402) == 25u,
          "F0165 reuses distant junk for the generated boulder");
    CHECK(!(raw[100 + 7 * 8 + 7] & 0x10u),
          "F0165 unlinks the reclaimed junk from its square");
}

static void test_f0165_arrow_generator_reclaims_weapon(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[600];
    uint16_t hand = THING_NONE;
    int x;

    memset(&dungeon, 0, sizeof(dungeon));
    memset(raw, 0, sizeof(raw));
    dungeon.level_count = 1;
    dungeon.level_widths[0] = dungeon.level_heights[0] = 8;
    dungeon.level_offsets[0] = 100;
    dungeon.square_bytes = 1;
    dungeon.raw_data = raw;
    dungeon.raw_size = sizeof(raw);
    dungeon.square_first_thing_base = 300;
    dungeon.square_first_thing_count = 2;
    dungeon.thing_data_bases[THING_TYPE_WEAPON] = 400;
    dungeon.thing_type_counts[THING_TYPE_WEAPON] = 1;
    dungeon.thing_data_bases[THING_TYPE_SENSOR] = 440;
    dungeon.thing_type_counts[THING_TYPE_SENSOR] = 1;
    raw[100 + 1 * 8 + 1] = 0x10u; /* Wall generator beside party. */
    raw[100 + 2 * 8] = (uint8_t)(6u << 5);
    raw[100 + 7 * 8 + 7] = 0x30u; /* Distant weapon. */
    for (x = 2; x < 8; ++x) test_put_le16(raw, 60 + x * 2, 1u);
    test_put_le16(raw, 300, (uint16_t)(THING_TYPE_SENSOR << 10));
    test_put_le16(raw, 302, (uint16_t)(THING_TYPE_WEAPON << 10));
    test_put_le16(raw, 400, THING_ENDOFLIST);
    test_put_le16(raw, 402, 29u);
    test_put_le16(raw, 440, THING_ENDOFLIST);
    test_put_le16(raw, 442, (uint16_t)((51u << 7) | DM1_SENSOR_WALL_OBJECT_GENERATOR_ROTATE));
    test_put_le16(raw, 444, (uint16_t)(DM1_EFFECT_SET << 3));
    test_put_le16(raw, 446, make_sensor_target(2, 0, 0));
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    profile.party_x = profile.party_y = 1;
    CHECK(csb_v1_runtime_trigger_wall_ornament_click_ex(&profile, 1, 1, 0, &hand) == 1,
          "C012 arrow generator triggers");
    /* DUNGEON.C F0167 calls F0166 without the bones flag, then F0165
     * reclaims eligible distant weapon when no free weapon slots remain. */
    CHECK(hand == (uint16_t)(THING_TYPE_WEAPON << 10) && test_get_le16(raw, 402) == 27u,
          "F0165 reuses distant weapon for the generated arrow");
    CHECK(!(raw[100 + 7 * 8 + 7] & 0x10u),
          "F0165 unlinks the reclaimed weapon from its square");
}

/* TIMELINE.C F0261:1846 drains newly inserted due events too.
 * MOVESENS.C F0272/F0268 schedule a zero-delay remote square event
 * during the C00 wall sensor pass. */
static void test_f0261_zero_delay_remote_sensor(void)
{
    CSB_V1_DungeonData dungeon;
    CSB_V1_RuntimeProfile profile;
    uint8_t raw[256];

    make_real_format_sensor_dungeon(&dungeon, raw, sizeof(raw), 0, 0,
        0, (uint16_t)((0x10u << 7) | 5u),
        (uint16_t)(DM1_EFFECT_HOLD << 3), make_sensor_target(2, 0, 0));
    raw[real_format_square_offset(2, 0)] = (uint8_t)(6u << 5);
    csb_v1_runtime_init(&profile, NULL);
    profile.chaos_magic.magic_initialized = 1;
    profile.dungeon_handle = &dungeon;
    queue_square_cell_event(&profile, DM1_EVENT_WALL, DM1_EFFECT_SET, 0, 0, 0);
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1, "F0261 processes the wall event");
    CHECK((raw[real_format_square_offset(2, 0)] & 4u) != 0,
          "F0261 processes the zero-delay remote fakewall in the same tick");
    CHECK(profile.timeline_queue.eventCount == 0,
          "F0261 leaves no expired remote event behind");
}

static void test_f0261_dispatch_limit(void)
{
    CSB_V1_RuntimeProfile profile;
    struct DM1_Event_V1 event;
    int i, added = 0;
    csb_v1_runtime_init(&profile, NULL);
    memset(&event, 0, sizeof(event));
    event.type = DM1_EVENT_WALL;
    event.map_time = DM1_MAP_TIME_MAKE(0, profile.game_time);
    for (i = 0; i < DM1_DISPATCH_MAX_PER_TICK + 1; ++i)
        if (csb_v1_runtime_add_timeline_event(&profile, &event) >= 0) ++added;
    CHECK(added == DM1_DISPATCH_MAX_PER_TICK + 1,
          "F0261 limit fixture queues one event beyond capacity");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.last_timeline_dispatch.count == DM1_DISPATCH_MAX_PER_TICK &&
          profile.timeline_queue.eventCount == 1,
          "F0261 bounds dispatch and retains the remaining due event");
    CHECK(csb_v1_runtime_tick_v1(&profile) == 1 &&
          profile.last_timeline_dispatch.count == 1 &&
          profile.timeline_queue.eventCount == 0,
          "F0261 drains the retained event on the following tick");
}

/* The ST_F20 aliases bind the same Atari GRAPHICS.DAT as ST20/ST21.
 * SOUND.C F0064/F0065 MEDIA168/167 selects one PSG slot and
 * distance < loud / < soft. F20 Towns scalar volumes must never
 * enter this path for the Atari-bound aliases. */
static void test_st_f20_alias_psg_queue(void)
{
    static const CSB_V1_VariantId variants[] = {
        CSB_V1_VARIANT_ST_F20E, CSB_V1_VARIANT_ST_F20J
    };
    for (size_t i = 0; i < sizeof(variants) / sizeof(variants[0]); ++i) {
        CSB_V1_RuntimeProfile p;
        CsbV1AudioRequest r;
        int16_t played, played_volume;
        int found = 0;
        csb_v1_runtime_init(&p, NULL);
        p.variant_id = variants[i];
        p.current_level = 0;
        p.party_x = p.party_y = 0;
        p.game_time = 100;
        memset(&r, 0, sizeof(r));
        r.soundIndex = 0;
        r.mapX = 2;
        r.mode = CSB_V1_MODE_PLAY_IF_PRIORITIZED;
        CHECK(csb_v1_runtime_request_source_sound(&p, &r) &&
              r.volume == 2 && r.priority == 11 &&
              p.audio_runtime.pendingSoundIndex == 0 &&
              p.audio_runtime.pendingVolume == 2 &&
              p.audio_runtime.fmtownsPendingVolume[0] == 0,
              "F20 alias queues one loud Atari PSG sound");
        r.soundIndex = 2;
        r.mapX = 3;
        CHECK(!csb_v1_runtime_request_source_sound(&p, &r) &&
              r.volume == 1 && p.audio_runtime.pendingSoundIndex == 0,
              "F20 soft sound cannot replace a loud PSG sound");
        r.mapX = 2;
        CHECK(csb_v1_runtime_request_source_sound(&p, &r) &&
              p.audio_runtime.pendingSoundIndex == 2 &&
              p.audio_runtime.pendingVolume == 2 &&
              p.audio_runtime.pendingPriority == 72,
              "F20 equal-volume PSG arbitration uses source priority");
        CHECK(csb_v1_audio_runtime_flush_pending(&p.audio_runtime) &&
              csb_v1_audio_runtime_completed_play_details_at(&p.audio_runtime, 1, &played, &played_volume) &&
              played == 2 && played_volume == 2,
              "F20 PSG flush records the winning loud table");
        r.soundIndex = 0;
        r.mapX = 5;
        r.mode = CSB_V1_MODE_PLAY_IMMEDIATELY;
        CHECK(csb_v1_runtime_request_source_sound(&p, &r) &&
              r.volume == 1 &&
              csb_v1_audio_runtime_completed_play_details_at(&p.audio_runtime, 2, &played, &played_volume) &&
              played == 0 && played_volume == 1,
              "F20 immediate sound uses the soft PSG table");
        r.mapX = 6;
        CHECK(!csb_v1_runtime_request_source_sound(&p, &r),
              "F20 rejects sound at the soft-distance boundary");
        r.mode = CSB_V1_MODE_PLAY_ONE_TICK_LATER;
        r.mapX = 10;
        CHECK(csb_v1_runtime_request_source_sound(&p, &r),
              "F20 schedules before evaluating distance");
        for (int j = 0; j < p.timeline_queue.maxEvents; ++j) {
            const struct DM1_Event_V1 *e = &p.timeline_queue.events[j];
            if (e->type == DM1_EVENT_PLAY_SOUND && e->c_effect == 0 &&
                e->c_cell == 0 && e->b_mapX == 10 &&
                e->map_time == DM1_MAP_TIME_MAKE(0, 101)) found = 1;
        }
        CHECK(found, "F20 C20 retains the sound index and location");
        csb_v1_runtime_cleanup(&p);
    }
}

/* CHAMPION.C F0286 calls PROJEXPL.C F0229/F0228 for each target
 * search. Even an axis-aligned attacker consumes one M006_RANDOM draw. */
static void test_f0286_target_random_stream(void)
{
    CSB_V1_RuntimeProfile p;
    uint32_t expected;
    memset(&p, 0, sizeof(p));
    p.party_state_valid = 1;
    p.csbwin_random_seed_valid = 1;
    p.csbwin_random_seed = 123u;
    p.party_x = 5;
    p.party_y = 5;
    p.party_state.ChampionCount = 1;
    p.party_state.Champions[0].CurrentHealth = 20;
    p.party_state.Champions[0].Cell = 0;
    expected = 123u * UINT32_C(0xbb40e62d) + UINT32_C(11);
    CHECK(csb_v1_runtime_f0286_target_champion_pc34(&p, 5, 4, 0) == 0,
                "F0286 selects the living champion");
    CHECK(p.csbwin_random_seed == expected,
                "F0286 advances G0349 for aligned target");
    p.csbwin_random_seed = 123u;
    CHECK(csb_v1_runtime_f0286_target_champion_pc34(&p, 4, 4, 0) == -1 &&
                p.csbwin_random_seed == 123u,
                "F0286 rejects diagonal distance before drawing");
}

static void test_f0267_public_skips_transit_sensor(void)
{
    CSB_V1_RuntimeProfile p;
    CSB_V1_DungeonData dungeon;
    uint8_t raw[256];
    make_real_format_square_event_dungeon(&dungeon, raw, sizeof(raw));
    dungeon.square_first_thing_base = 120;
    dungeon.square_first_thing_count = 3;
    dungeon.thing_data_bases[1] = 136;
    dungeon.thing_type_counts[1] = 1;
    dungeon.thing_data_bases[3] = 160;
    dungeon.thing_type_counts[3] = 1;
    dungeon.thing_data_bases[5] = 176;
    dungeon.thing_type_counts[5] = 1;
    raw[real_format_square_offset(0, 1)] = (1u << 5) | 0x10u;
    raw[real_format_square_offset(1, 1)] = (5u << 5) | 0x18u;
    raw[real_format_square_offset(2, 1)] = (1u << 5) | 0x10u;
    test_put_le16(raw, 60, 0);
    test_put_le16(raw, 62, 1);
    test_put_le16(raw, 64, 2);
    test_put_le16(raw, 120, 5u << 10);
    test_put_le16(raw, 122, 1u << 10);
    test_put_le16(raw, 124, 0xfffeu);
    test_put_le16(raw, 136, 3u << 10);
    test_put_le16(raw, 138, 2u | (1u << 5) | (2u << 13));
    test_put_le16(raw, 140, 0);
    test_put_le16(raw, 160, 0xfffeu);
    test_put_le16(raw, 162, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_put_le16(raw, 164, (DM1_EFFECT_SET << 3) | 0x04u);
    test_put_le16(raw, 166, make_sensor_target(0, 0, 0));
    test_put_le16(raw, 176, 0xfffeu);
    test_put_le16(raw, 178, 0);
    csb_v1_runtime_init(&p, NULL);
    p.dungeon_handle = &dungeon;
    p.current_level = 0;
    p.party_x = p.party_y = 2;
    CHECK(csb_v1_runtime_f0267_move_original_object(&p, 5u << 10,
              0, 0, 1, 0, 1, 1) == 1, "F0267 moves original object");
    CHECK(test_get_le16(raw, 120) == 0xfffeu &&
          test_get_le16(raw, 124) == (5u << 10),
          "F0267 links directly to the final square");
    CHECK(test_get_le16(raw, 162) == DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT,
          "F0267 does not consume a one-shot sensor on the transit square");
    p.dungeon_handle = NULL;
    csb_v1_runtime_cleanup(&p);
}

int main(void)
{
    test_f0267_public_skips_transit_sensor();
    test_f0286_target_random_stream();
    test_st_f20_alias_psg_queue();
    test_f0261_zero_delay_remote_sensor();
    test_f0261_dispatch_limit();
    test_f0165_arrow_generator_reclaims_weapon();
    test_f0165_boulder_generator_reclaims_junk();
    test_f0247_launcher_cell_before_allocation();
    test_f0275_generator_exhaustion();
    test_f0248_inactive_gate_without_remote_target();
    test_f0248_local_gate_without_remote_target();
    test_f0377_front_wall_sensor_face();
    test_f0275_wall_click_requires_leader();
    test_f0274_chest_possession_sensor();
    test_f0276_floor_object_party_occupancy();
    test_f0276_group_floor_object_occupancy();
    test_f0276_group_local_rotation();
    test_f0276_object_local_rotation();
    test_wall_f0272_remote_flags();
    test_input_floor_object_sensor_ignores_party();
    test_csb_f0284_compass_status_refresh();
    test_csb_f0338_torch_icon_tiers();
    test_csb_f0329_cursor_throw_ownership();
    test_native_champion_panel_is_not_death();
    test_f0314_wake_queue();
    test_csb_f0205_opposite_turn_shared_rng();
    test_csb_f0207_projectile_sound_fallback();
    test_csb_f0207_attack_any_champion();
    test_csb_c72_signed_shield_expiry();
    test_f0224_c24_native_lifecycle();
    test_f0224_c29_chaos_reaction();
    test_native_scent_word_bit_order();
    test_csb_f0304_throw_experience();
    test_csb_f0330_c11_lifecycle();
    test_csb_f0401_influence_experience();
    test_csb_f0326_shoot_pool_and_order();
    test_csb_f0253_refill_cursed_modifiers();
    test_csb_f0302_chest_load();
    test_csb_f0302_equipment_modifiers();
    test_csb_c11_quiver_weapon_slot_modifiers();
    test_csb_f0300_f0301_acting_champion();
    test_csb_f0300_hand_object_state();
    test_csb_f0321_psychic_source_factor();
    test_csb_f0321_elemental_slot_order();
    test_csb_f0328_removes_action_hand_modifiers();
    test_csb_f0325_pending_stamina_damage();
    test_csb_f0328_throw_stamina_underflow();
    test_csb_f0390_runtime_acting_order();
    test_csb_f0322_native_poison_words();
    test_csb_f0207_damage_direction_byte_boundary();
    test_csb_f0390_champion_damage_directions();
    printf("=== CSB V1 Runtime Tick Accumulator Follow-up ===\n\n");
    test_subquantum_frame_slices_fire_one_tick();
    test_multi_quantum_tick_and_due_probe();
    test_tick_v1_steps_exactly_once_and_honors_stop_states();
    test_csb_f0320_wound_dirty_flag();
    test_csb_f0320_damage_display_and_c12_priority();
    test_csb_f0319_reassigns_dead_caster();
    test_csb_f0319_death_clears_entry_and_faces_party();
    test_csb_f0002_final_damage_stops_clock();
    test_csb_f0319_party_dead_without_leader();
    test_csb_party_scents_decay_on_source_tick_boundaries();
    test_csb_f0331_temporary_experience_cadence();
    test_csb_skill_temp_native_word_signedness();
    test_csb_f0304_statistic_byte_wrap();
    test_csb_frozen_group_dispatch();
    test_csb_freeze_life_clock();
    test_csb_f0331_needs_and_statistics();
    test_csb_f0165_zokathra_reclaims_junk();
    test_csb_f0412_zokathra();
    test_csb_f0412_ku_potion();
    test_csb_f0411_f0412_flask();
    test_csb_f0412_torch();
    test_csb_f0412_fireball();
    test_csb_f0412_lightning();
    test_csb_f0412_open_door();
    test_csb_f0412_weaken();
    test_csb_detached_runtime_cleanup();
    test_csb_f0225_no_chaos();
    test_csb_f0225_chaos_square(0x30, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE_OBJECT);
    test_csb_f0225_chaos_square(0x30, DM1_SENSOR_FLOOR_THERON_PARTY_CREATURE);
    test_csb_f0225_chaos_square(0x30, DM1_SENSOR_FLOOR_CREATURE);
    test_csb_f0225_chaos_square(0x30, -1);
    test_csb_f0225_chaos_square(0x30, -2);
    test_csb_f0225_chaos_square(0x30, -3);
    test_csb_f0225_chaos_square(0x20, 0); /* corridor */
    test_csb_f0225_chaos_square(0x40, 0); /* closed pit */
    test_csb_f0225_chaos_square(0x49, 0); /* open but imaginary pit */
    test_csb_f0225_chaos_square(0x48, 0); /* open pit: C23 levitates */
    test_csb_f0225_chaos_square(0x90, 0); /* C00 door, closed */
    test_csb_f0225_chaos_square(0x95, 0); /* C00 door, open */
    test_csb_f0446_preparation();
    test_csb_f0446_frames();
    test_csb_f0446_cleanup();
    test_csb_f0225_endgame_guard();
    test_csb_f0412_poison();
    test_csb_f0412_footprints();
    test_csb_f0412_vision();
    test_csb_f0412_light_and_darkness();
    test_csb_f0412_party_shield();
    test_csb_f0407_action_light();
    test_csb_f0407_action_window();
    test_csb_f0407_media_action_base_xp();
    test_csb_f0403_action_shields();
    test_csb_f0403_native_charge_status();
    test_csb_f0412_fire_shield();
    test_csb_f0412_magic_map();
    test_csb_magic_map_expiry();
    test_csb_c70_light_decay();
    test_csb_invisibility_expiry_marks_champion_icons();
    test_csb_overlapping_spell_expiry();
    test_timeline_events_fire_before_game_time_increment();
    test_f0249_audible_teleporter_moves_object_silently();
    test_f0249_pit_then_teleporter_skips_intermediate_sensor();
    test_f0267_initial_stairs_cell();
    test_f0267_initial_stairs_skips_intermediate_sensor();
    test_f0267_teleporter_stairs_skips_intermediate_sensor();
    test_f0267_object_chain_edition_limit();
    test_f0267_public_chain_edition_limit();
    test_f0267_self_teleporter_rotated_cell();
    test_f0249_chained_teleporter_skips_intermediate_sensor();
    test_csb_open_pit_moves_empty_party();
    test_csb_fakewall_empty_party_overdue();
    test_csb_door_command_hands_off_to_animation();
    test_csb_door_empty_party_retries();
    test_csb_door_saved_overdue_deadline();
    test_csb_door_saved_rattle();
    test_csb_door_crush_reopens_on_party();
    test_csb_f0311_dexterity();
    test_csb_door_closed_trigger_noop();
    test_timeline_square_events_mutate_real_format_map_bytes();
    test_csb_f0185_generator_buzz();
    test_csb_f0245_generator_shared_stream();
    test_csb_f0245_party_text_message();
    test_timeline_corridor_text_and_generator_mutations();
    test_c37_group_approach_without_champions();
    test_c37_group_approach_creates_empty_destination_thing_list();
    test_csb_bump_freeze_creation();
    test_c31_party_bump_enters_attack_and_clears_stale_group_work();
    test_c31_flee_retarget_consumes_source_direction_roll();
    test_c31_grey_lord_attack_ticks_are_media_specific();
    test_c29_danger_reaction_uses_absolute_escape_direction();
    test_c30_projectile_reaction_ignores_attacking_group();
    test_c30_projectile_reaction_behind_facing_turns_without_moving();
    test_c30_projectile_reaction_visible_party_falls_through_to_c29();
    test_c37_wander_uses_shared_rng_absolute_direction();
    test_c37_wander_respects_last_move_cadence();
    test_c37_hidden_approach_respects_last_move_cadence();
    test_c37_wary_creature_rejects_disallowed_teleporter();
    test_c37_group_approach_turns_moved_group_per_creature();
    test_c37_archenemy_double_move_requests_buzz();
    test_c37_f0204_fluxcage_alternate_candidate();
    test_c37_visible_diagonal_consumes_f0228();
    test_c37_visible_diagonal_party_starts_pursuit();
    test_c32_visible_adjacent_party_enters_attack();
    test_c37_wander_follows_fresh_party_scent();
    test_c37_back_facing_party_does_not_trigger_attack();
    test_c37_hidden_approach_uses_ordered_fallback();
    test_c37_f0202_exhaustion_preserves_group();
    test_c37_vertical_material_door_blocks_short_creature();
    test_f0241_vertical_door_group_collision();
    test_f0209_frozen_impact_reaction();
    test_f0209_immobile_reaction_priority();
    test_c37_blocked_wall_mirrors_half_square_pair_direction();
    test_c37_half_square_direction_debounces_same_tick();
    test_c37_attack_entry_turns_active_group_per_creature();
    test_c38_signed_luck_snapshot();
    test_c38_poison_followup_and_c75_tick();
    test_c38_giggler_stolen_neck_charge();
    test_c38_giggler_flee_duration();
    test_c38_giggler_f0308_luck();
    test_c38_giggler_action_hand_state();
    test_csb_f0230_f31_night_vision_palette();
    test_csb_f0200_atari_adjacent_sight();
    test_csb_f0200_atari_invisible_adjacent();
    test_csb_f0193_media015_steals_ready_hand();
    test_c38_giggler_steals_hand_slots_into_group_slot_chain();
    test_c38_giggler_removes_equipped_object_modifiers();
    test_c38_poison_uses_vitality();
    test_c38_red_dragon_launches_source_projectile();
    test_csb_f0213_fire_resistance_uses_resistances_nibble();
    test_csb_f0213_giggler_death_has_no_fixed_drop_sound();
    test_csb_f0213_c19_nonmaterial_live_damage();
    test_csb_potion_shield_native_event();
    test_csb_f0349_candidate_hand_guard();
    test_csb_f0349_vi_potion_without_random();
    test_csb_f0297_f0298_floor_hand_load();
    test_csb_f0216_champion_junk();
    test_csb_f0328_projectile_overflow_drops_object();
    test_csb_f0297_f0298_cursor_load_transfer();
    test_csb_f0328_c10_party_impact();
    test_csb_f0406_shoot_facing();
    test_csb_f0216_natural_projectile_source_adapter();
    test_csb_swamp_slime_creates_source_slime_thing();
    test_csb_swamp_slime_c49_poison_effect();
    test_c38_attack_event_runs_while_group_approaches();
    test_c38_fleeing_group_uses_c5_flee_path();
    test_c7_reached_hidden_target_requeues_wander();
    test_c5_hidden_party_walks_toward_home();
    test_c5_flee_uses_target_secondary_direction();
    test_c5_flee_from_coincident_target();
    test_c38_source_projectile_random_branches();
    test_c38_media720_diagonal_ranged_attack();
    test_c38_updates_only_attacking_creature_direction();
    test_c38_no_champion_schedules_next_behavior();
    test_c33_adjacent_approach_enters_attack();
    test_c33_approach_retains_behavior_timer();
    test_c38_turn_preserves_aspect_deadline();
    test_c38_preserves_remaining_aspect_ticks();
    test_csb_f0179_animated_armour_sound_edition();
    test_c38_attacking_aspect_continues_without_damage();
    test_c38_last_probe_blocked_by_party();
    test_c38_walk_to_reached_target();
    test_c38_lost_sight_stops_group_attack();
    test_c38_melee_shared_random_stream();
    test_c38_centered_prefer_back_row_rng();
    test_c38_packed_group_impact_cell();
    test_c38_stale_creature_ordinal();
    test_c38_centered_cell_shuffle();
    test_c38_cell_move_carries_aspect_deadline();
    test_c38_quarter_square_repositions_before_melee();
    test_c38_invisibility_media_sight();
    test_c38_rechecks_group_sight_before_turning();
    test_c38_closed_door_visibility_uses_map_door_set();
    test_f20_f31_wander_smells_unseen_party();
    test_c38_hidden_party_returns_to_group_approach();
    test_c37_group_approach_teleporter_rotation();
    test_c37_group_stair_transition();
    test_explosion_c25_persistent_smoke_requeues_until_depleted();
    test_runtime_save_roundtrips_projectiles_and_explosions();
    test_csb_f0324_c25_rejected_slots_advance_rng();
    test_csb_f0321_normal_poison_cloud_rest();
    test_csb_f0321_zero_lightning_wakes();
    test_csb_f0321_canceled_fire_does_not_wake();
    test_csb_f0307_zero_antifire();
    test_explosion_c25_party_damage_and_group_hp_writeback();
    test_f0190_death_transaction_rolls_back_bad_slot_chain();
    test_explosion_c25_door_destruction_writeback();
    test_timeline_wall_gate_and_generator_sensor_mutations();
    test_input_forward_c008_party_possession_sensor();
    test_csb_f0318_death_drops_slots_in_source_order();
    test_csb_f0313_zero_vitality();
    test_csb_wall_collision_rejected_damage();
    test_csb_blocked_input_variant_policy();
    test_input_current_stairs_turn_and_back_take_stairs();
    test_csb_stairs_sensor_source_versions();
    test_floor_version_checker_edition_thresholds();
    test_input_floor_sensor_leave_before_enter();
    test_input_turn_nondirectional_hold_sensor();
    test_input_turn_directional_floor_sensor();
    test_input_command_queue_turn_reaches_runtime_party_state();
    test_input_command_queue_move_boundary_does_not_claim_movement();
    test_csbwin_gameblock2_summary_applies_runtime_handoff();
    test_csbwin_item16_claims_live_ai_ownership();
    test_csb_f0407_closed_door_actions();
    test_csb_f0402_facing_and_action_skill();
    test_csb_melee_action_returns_native_hp_receipt();
    test_csb_media029_f0308_luck_range();
    test_csbwin_resume_file_applies_runtime_handoff();
    test_csbwin_extended_resume_file_handoff();
    test_csbwin_core_save_export_roundtrips_runtime();
    test_csbwin_resume_restores_appended_dsa_tracing();
    test_offparty_group_events_use_media240_random_step();
    test_offparty_group_c37_uses_media357_movement_ticks();
    test_offparty_teleporter_uses_creature_wariness();
    test_offparty_group_teleporter_hands_off_to_party_map();
    test_csb_f0377_fountain();
    printf("\nPASSED: %d\nFAILED: %d\n", passed, failed);
    if (failed == 0) {
        puts("ok: CSB V1 runtime tick boundary accumulates sub-55ms frame slices, fires source-locked V1 quanta, and dispatches timeline events before game_time increments");
        puts("sourceEvidence=ReDMCSB TIMELINE.C F0235/F0240/F0261 lines 702-708,1833-1850; GAMELOOP.C F0002 lines 69-124; COMMAND.C F0380 lines 2383-2429");
        puts("ok: CSB V1 runtime input queue processes one source TURN_RIGHT into party_dir and champion Cell/Direction state without claiming full movement/playability");
        puts("sourceEvidence=ReDMCSB COMMAND.C F0380 lines 2075-2127,2150-2156; CLIKMENU.C F0365 lines 156-173; CHAMPION.C F0284 lines 117-130");
    }
    return failed == 0 ? 0 : 1;
}
