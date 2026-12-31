#include "dm1_v1_amiga_graphics_dat.h"
#include "audio_sdl_m11.h"
#include "dm1_v1_sound_pc34_compat.h"
#include "dm1_v1_resurrection_pc34_compat.h"
#include "dm1_v1_original_save_pc34_handoff.h"
#include "memory_runtime_dynamics_pc34_compat.h"
#include "dm1_v1_amiga_swsh.h"
#include "dm1_v1_amiga_title_f0437.h"
#include "dm1_v1_original_save_amiga_handoff.h"
#include "dm1_v1_original_save_atari_handoff.h"
#include "dm1_v1_group_state_bundle_pc34_compat.h"
#include "dm1_v1_original_save_classifier.h"
#include "asset_find_by_hash.h"
#include "firestaff_amiga_adf.h"
#include "firestaff_zip_extract.h"
#include "m11_game_view.h"
#include "dm1_v1_viewport_runtime_materialization_pc34_compat.h"
#include "memory_dungeon_dat_pc34_compat.h"
#include "memory_tick_orchestrator_pc34_compat.h"
#include "dm1_v1_event_timer_pc34_compat.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_pass = 0, g_fail = 0;
static const char *g_atari_v10_save_path;
static int g_atari_v10_expect_part_rejection;
static int g_atari_v10_expect_english_reference_pose;
#define CHECK(cond, msg) do { \
    if (cond) { g_pass++; } \
    else { g_fail++; printf("FAIL %s\n", msg); } \
} while (0)

static uint16_t test_read_be16(const uint8_t *bytes) {
    return (uint16_t)(((uint16_t)bytes[0] << 8) | bytes[1]);
}

static int test_atari_find_group_square(const struct GameWorld_Compat *world,
                                        int wanted_group,
                                        int *out_map_index,
                                        int *out_map_x,
                                        int *out_map_y) {
    int map_index;
    int matches = 0;
    if (!world || !world->dungeon || !world->things || wanted_group < 0 ||
        !out_map_index || !out_map_x || !out_map_y) return 0;
    for (map_index = 0; map_index < world->dungeon->header.mapCount;
         ++map_index) {
        int x;
        for (x = 0; x < world->dungeon->maps[map_index].width; ++x) {
            int y;
            for (y = 0; y < world->dungeon->maps[map_index].height; ++y) {
                unsigned short thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                    world->dungeon, world->things, map_index, x, y);
                int safety = 0;
                while (thing != THING_NONE && thing != THING_ENDOFLIST &&
                       safety++ < 64) {
                    if (THING_GET_TYPE(thing) == THING_TYPE_GROUP &&
                        (int)THING_GET_INDEX(thing) == wanted_group) {
                        ++matches;
                        *out_map_index = map_index;
                        *out_map_x = x;
                        *out_map_y = y;
                    }
                    thing = F0512_DUNGEON_GetThingNext_Compat(world->things,
                                                               thing);
                }
                if (safety >= 64) return 0;
            }
        }
    }
    return matches == 1;
}

static uint32_t test_read_be32(const uint8_t *bytes) {
    return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
           ((uint32_t)bytes[2] << 8) | bytes[3];
}

static void test_write_be16(uint8_t *bytes, uint16_t value) {
    bytes[0] = (uint8_t)(value >> 8u);
    bytes[1] = (uint8_t)value;
}

static uint16_t test_atari_f0419_decode(uint8_t *bytes, size_t byte_count,
                                        uint16_t key) {
    uint16_t checksum = key;
    size_t index;
    for (index = 0u; index < byte_count / 2u; ++index) {
        uint16_t encrypted = test_read_be16(bytes + index * 2u);
        uint16_t plain = (uint16_t)(encrypted ^ key);
        checksum = (uint16_t)(checksum + encrypted + plain);
        test_write_be16(bytes + index * 2u, plain);
        key = (uint16_t)(key + (uint16_t)(byte_count / 2u - index));
    }
    return checksum;
}

static uint16_t test_atari_f0419_encode(const uint8_t *plain,
                                        uint8_t *bytes, size_t byte_count,
                                        uint16_t key) {
    uint16_t checksum = key;
    size_t index;
    for (index = 0u; index < byte_count / 2u; ++index) {
        uint16_t value = test_read_be16(plain + index * 2u);
        uint16_t encrypted = (uint16_t)(value ^ key);
        checksum = (uint16_t)(checksum + encrypted + value);
        test_write_be16(bytes + index * 2u, encrypted);
        key = (uint16_t)(key + (uint16_t)(byte_count / 2u - index));
    }
    return checksum;
}

static uint16_t test_atari_header_first_checksum(const uint8_t *header) {
    uint16_t checksum = 0u;
    size_t index;
    for (index = 0u; index < 32u; ++index) {
        const uint8_t *row = header + index * 8u;
        checksum = (uint16_t)(checksum + test_read_be16(row));
        checksum = (uint16_t)(checksum ^ test_read_be16(row + 2u));
        checksum = (uint16_t)(checksum - test_read_be16(row + 4u));
        checksum = (uint16_t)(checksum ^ test_read_be16(row + 6u));
    }
    return checksum;
}

/* Rewrite one authenticated Atari part in memory. Used only to produce a
 * checksum-valid orphan-event regression from the local authentic fixture. */
static int test_atari_rewrite_part(uint8_t *save, size_t save_size,
                                   const Dm1V1AtariSaveF0435Receipt *receipt,
                                   unsigned int part_index,
                                   uint8_t *plain_part) {
    uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
    uint16_t header_key;
    uint16_t part_key;
    uint16_t expected_header_sum = 0u;
    size_t index;
    if (!save || !receipt || !plain_part || part_index >=
            DM1_V1_ATARI_SAVE_PART_COUNT ||
        save_size < sizeof(header) ||
        receipt->part_offsets[part_index] > save_size ||
        receipt->part_byte_counts[part_index] >
            save_size - receipt->part_offsets[part_index]) return 0;
    memcpy(header, save, sizeof(header));
    header_key = test_read_be16(header + 20u);
    (void)test_atari_f0419_decode(header + 256u, 256u, header_key);
    part_key = test_read_be16(header + 310u + part_index * 2u);
    test_write_be16(header + 342u + part_index * 2u,
        test_atari_f0419_encode(
            plain_part, save + receipt->part_offsets[part_index],
            receipt->part_byte_counts[part_index], part_key));
    for (index = 0u; index < 128u; ++index) {
        expected_header_sum = (uint16_t)(expected_header_sum +
            test_read_be16(header + 256u + index * 2u));
    }
    test_write_be16(header + 254u, 0u);
    test_write_be16(header + 254u,
        (uint16_t)(test_atari_header_first_checksum(header) ^
                   expected_header_sum));
    if (test_atari_header_first_checksum(header) != expected_header_sum) {
        return 0;
    }
    (void)test_atari_f0419_encode(header + 256u, header + 256u, 256u,
                                  header_key);
    memcpy(save, header, sizeof(header));
    return 1;
}

/* F0434 stores map descriptors, the compact per-column table, SFT and text
 * ahead of DB0..DB15.  This test-only cursor intentionally follows the A20
 * big-endian header itself, so a host-endian loader cannot accidentally make
 * the Group/Projectile byte-field assertion pass. */
static size_t test_amiga_tail_thing_offset(const uint8_t *tail,
                                           size_t tail_size,
                                           unsigned int wanted_type) {
    static const uint8_t record_bytes[16] = {
        4u, 6u, 4u, 8u, 16u, 4u, 4u, 4u,
        4u, 8u, 4u, 0u, 0u, 0u, 8u, 4u
    };
    size_t cursor;
    unsigned int columns = 0u;
    unsigned int map;
    unsigned int type;
    if (!tail || wanted_type >= 16u || tail_size < 44u) return 0u;
    for (map = 0u; map < tail[4u]; ++map) {
        size_t map_offset = 44u + (size_t)map * 16u;
        if (map_offset + 10u > tail_size) return 0u;
        columns += ((unsigned int)(test_read_be16(tail + map_offset + 8u) >> 6u) & 0x1fu) + 1u;
    }
    cursor = 44u + (size_t)tail[4u] * 16u + (size_t)columns * 2u +
             (size_t)test_read_be16(tail + 10u) * 2u +
             (size_t)test_read_be16(tail + 6u) * 2u;
    for (type = 0u; type < wanted_type; ++type) {
        cursor += (size_t)test_read_be16(tail + 12u + type * 2u) *
                  record_bytes[type];
    }
    return cursor <= tail_size ? cursor : 0u;
}

static void test_null_rejection(void) {
    CHECK(dm1_v1_amiga_graphics_probe(NULL, 0) == 0, "null_data");
    CHECK(dm1_v1_amiga_graphics_probe(NULL, 1000) == 0, "null_data_nonzero_size");
}

static void test_small_rejection(void) {
    uint8_t buf[4] = {0x02, 0x3f, 0x00, 0x00};
    CHECK(dm1_v1_amiga_graphics_probe(buf, 4) == 0, "too_small");
}

static void test_wrong_count(void) {
    uint8_t buf[400000];
    memset(buf, 0, sizeof(buf));
    buf[0] = 0x00; buf[1] = 0x01; /* count=1 in BE */
    CHECK(dm1_v1_amiga_graphics_probe(buf, 400000) == 0, "wrong_count");
}

static void test_pc34_format_rejection(void) {
    uint8_t buf[400000];
    memset(buf, 0, sizeof(buf));
    buf[0] = 0x01; buf[1] = 0x80; /* 0x8001 LE marker */
    CHECK(dm1_v1_amiga_graphics_probe(buf, 400000) == 0, "pc34_marker");
}

static void test_zeroed_header_rejection(void) {
    /* A truncated all-zero header is malformed; this is a rejection boundary,
     * not a substitute graphics fixture. */
    uint16_t count = 575;
    size_t header = 2 + (size_t)count * 4;
    uint8_t *buf = calloc(header, 1);
    buf[0] = (uint8_t)(count >> 8);
    buf[1] = (uint8_t)(count & 0xff);
    /* All comp/decomp are 0, data area = 0, size = header */
    CHECK(dm1_v1_amiga_graphics_probe(buf, header) == 0, "zeroed_header_too_small");
    free(buf);
}

static void test_receipt_null(void) {
    CHECK(dm1_v1_amiga_graphics_receipt(NULL, 0, NULL) == -1, "receipt_null");
}

static void test_atari_planar_portrait_to_runtime(void) {
    uint8_t source[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES];
    uint8_t decoded[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES];
    uint8_t inplace[DM1_V1_ATARI_SAVE_PORTRAIT_BYTES];
    unsigned int y;
    int passed = 1;
    memset(source, 0, sizeof(source));
    memset(decoded, 0, sizeof(decoded));
    for (y = 0u; y < 29u; ++y) {
        unsigned int group;
        for (group = 0u; group < 2u; ++group) {
            unsigned int plane;
            for (plane = 0u; plane < 4u; ++plane) {
                uint16_t word = 0u;
                unsigned int bit;
                for (bit = 0u; bit < 16u; ++bit) {
                    const unsigned int x = group * 16u + bit;
                    const unsigned int color = (x + y) & 15u;
                    if (color & (1u << plane)) {
                        word |= (uint16_t)(0x8000u >> bit);
                    }
                }
                {
                    const size_t offset = (size_t)y * 16u + group * 8u +
                                          plane * 2u;
                    source[offset] = (uint8_t)(word >> 8u);
                    source[offset + 1u] = (uint8_t)word;
                }
            }
        }
    }
    CHECK(dm1_v1_original_save_atari_portrait_to_runtime_bytes(
              source, decoded), "atari_planar_portrait_conversion_accepts_buffers");
    for (y = 0u; y < 29u; ++y) {
        unsigned int x;
        for (x = 0u; x < 32u; ++x) {
            const uint8_t byte = decoded[(size_t)y * 16u + x / 2u];
            const unsigned int actual = (x & 1u) ? (byte & 15u) : (byte >> 4u);
            if (actual != ((x + y) & 15u)) passed = 0;
        }
    }
    CHECK(passed, "atari_planar_portrait_conversion_preserves_all_4bpp_pixels");
    memcpy(inplace, source, sizeof(inplace));
    CHECK(dm1_v1_original_save_atari_portrait_to_runtime_bytes(inplace, inplace) &&
              memcmp(inplace, decoded, sizeof(inplace)) == 0,
          "atari_planar_portrait_conversion_supports_in_place_output");
    CHECK(!dm1_v1_original_save_atari_portrait_to_runtime_bytes(NULL, decoded) &&
              !dm1_v1_original_save_atari_portrait_to_runtime_bytes(source, NULL),
          "atari_planar_portrait_conversion_rejects_null_buffers");
}

static void test_compressed_rejection(void) {
    uint16_t count = 575;
    size_t header = 2 + (size_t)count * 4;
    size_t total = header + 400000;
    uint8_t *buf = calloc(total, 1);
    buf[0] = (uint8_t)(count >> 8);
    buf[1] = (uint8_t)(count & 0xff);
    /* comp[0] != decomp[0] */
    buf[2] = 0x00; buf[3] = 0x10;
    buf[2 + count * 2] = 0x00; buf[2 + count * 2 + 1] = 0x20;
    CHECK(dm1_v1_amiga_graphics_probe(buf, total) == 0, "compressed_rejected");
    free(buf);
}

static void test_a36_raw_extended_sound_index(void) {
    const uint16_t count = 1024u;
    const uint16_t index = 671u; /* DATA.C MEDIA719 A36 C00 sound. */
    const size_t payload = 4u + (size_t)count * 8u;
    const size_t previous_bytes = 2u;
    const size_t size = payload + previous_bytes + 4u;
    uint8_t *buf = calloc(size, 1u);
    uint8_t output[8] = {0};
    size_t output_size = 0u;
    const uint8_t expected[4] = {0x00u, 0x02u, 0x7fu, 0x80u};
    if (!buf) {
        CHECK(0, "a36_raw_allocate");
        return;
    }
    buf[0] = 0x80u;
    buf[1] = 0x01u;
    buf[2] = (uint8_t)(count >> 8u);
    buf[3] = (uint8_t)count;
    buf[4u + (size_t)index * 2u] = 0u;
    buf[5u + (size_t)index * 2u] = sizeof(expected);
    buf[4u + (size_t)count * 2u + (size_t)index * 2u] = 0u;
    buf[5u + (size_t)count * 2u + (size_t)index * 2u] = sizeof(expected);
    /* A preceding F0466 bitmap has different packed and expanded sizes.
     * F0490's NOT_EXPANDED route skips its packed bytes without expanding it. */
    buf[4u + 10u * 2u + 1u] = (uint8_t)previous_bytes;
    buf[4u + (size_t)count * 2u + 10u * 2u + 1u] = 4u;
    buf[payload] = 0xa5u;
    buf[payload + 1u] = 0x5au;
    memcpy(buf + payload + previous_bytes, expected, sizeof(expected));
    CHECK(dm1_v1_amiga36_graphic_read_raw(buf, size, index, output,
              sizeof(output), &output_size) == 1 &&
          output_size == sizeof(expected) &&
          memcmp(output, expected, sizeof(expected)) == 0,
          "a36_raw_reads_media719_index_above_legacy_575");
    CHECK(dm1_v1_amiga36_graphic_read_raw(buf, size, count, output,
              sizeof(output), &output_size) == 0 && output_size == 0u,
          "a36_raw_rejects_index_outside_source_count");
    CHECK(dm1_v1_amiga36_graphic_read_raw(buf, payload - 1u, index, output,
              sizeof(output), &output_size) == 0 && output_size == 0u,
          "a36_raw_rejects_truncated_index_tables");
    free(buf);
}

static void test_a36_audio_busy_pair_reuse(void) {
    const uint16_t count = 1024u;
    const uint16_t index = 671u;
    const size_t sample_bytes = 2048u;
    const size_t item_bytes = sample_bytes + 2u;
    const size_t payload = 4u + (size_t)count * 8u;
    const size_t total = payload + item_bytes;
    uint8_t *graphics = calloc(total, 1u);
    M11_AudioState audio;
    SDL_AudioStream *first, *second;
    unsigned int device_period = 72800u / 112u;
    unsigned int source_rate = 3579545u / device_period;
    unsigned int samples = (unsigned int)((sample_bytes *
        M11_AUDIO_SAMPLE_RATE + source_rate - 1u) / source_rate);
    Uint64 started, elapsed;
    if (!graphics) {
        CHECK(0, "a36_audio_fixture_allocate");
        return;
    }
    memset(&audio, 0, sizeof(audio));
    graphics[0] = 0x80u;
    graphics[1] = 0x01u;
    graphics[2] = (uint8_t)(count >> 8u);
    graphics[3] = (uint8_t)count;
    graphics[4u + (size_t)index * 2u] = (uint8_t)(item_bytes >> 8u);
    graphics[5u + (size_t)index * 2u] = (uint8_t)item_bytes;
    graphics[4u + (size_t)count * 2u + (size_t)index * 2u] =
        (uint8_t)(item_bytes >> 8u);
    graphics[5u + (size_t)count * 2u + (size_t)index * 2u] =
        (uint8_t)item_bytes;
    graphics[payload] = 0u;
    graphics[payload + 1u] = 2u;
    for (size_t i = 0u; i < sample_bytes; ++i)
        graphics[payload + 2u + i] = (uint8_t)(i * 37u);
    if (!M11_Audio_Init(&audio) || audio.backend != M11_AUDIO_BACKEND_SDL3 ||
        !M11_Audio_PlayDm1Amiga36Sound(&audio, graphics, total, 0, 10u, 10u) ||
        !M11_Audio_PlayDm1Amiga36Sound(&audio, graphics, total, 0, 20u, 20u)) {
        CHECK(0, "a36_audio_two_busy_pairs");
        goto done;
    }
    first = (SDL_AudioStream *)audio.dm1AmigaStereoStream[0];
    second = (SDL_AudioStream *)audio.dm1AmigaStereoStream[1];
    if (!first || !second ||
        (SDL_GetAudioStreamQueued(first) <= 0 &&
         SDL_GetAudioStreamAvailable(first) <= 0) ||
        (SDL_GetAudioStreamQueued(second) <= 0 &&
         SDL_GetAudioStreamAvailable(second) <= 0)) {
        CHECK(0, "a36_audio_both_pairs_remain_busy");
        goto done;
    }
    started = SDL_GetTicksNS();
    if (!M11_Audio_PlayDm1Amiga36Sound(&audio, graphics, total, 0,
                                       15u, 15u)) {
        CHECK(0, "a36_audio_third_request_admitted");
        goto done;
    }
    elapsed = SDL_GetTicksNS() - started;
    CHECK(audio.dm1AmigaStereoStream[0] == first &&
          audio.dm1AmigaStereoStream[1] == second &&
          audio.dm1AmigaStereoLeftVolume[0] == 15u &&
          audio.dm1AmigaStereoLeftVolume[1] == 20u &&
          elapsed >= (Uint64)samples * 1000000000u /
                     M11_AUDIO_SAMPLE_RATE / 2u,
          "a36_audio_waits_for_quieter_pair_before_reuse");
done:
    M11_Audio_Shutdown(&audio);
    free(graphics);
}

typedef struct {
    int found;
    int valid;
    int executable_found;
    unsigned int immediate_color_writes;
    unsigned int copper_color_base_writes;
    unsigned int copper_caller_palette_handoffs;
    unsigned int copper_builder_calls;
    unsigned int copper_fade_producer_signatures;
    unsigned int copper_fade_builder_calls;
    int copper_builder_found;
    size_t copper_builder_offset;
    DM1_V1_AmigaGraphicsReceipt receipt;
    uint8_t *bytes;
    size_t size;
    uint8_t *swshBytes;
    size_t swshSize;
} RealGraphicsReceipt;

typedef struct {
    unsigned int file_count;
    size_t byte_count;
    int primary_classified;
    DM1OriginalSaveClassifyResult primary;
    int primary_f0435_result;
    Dm1V1AmigaSaveF0435Receipt primary_f0435;
    int primary_global_result;
    Dm1V1AmigaSaveF0435GlobalData primary_global;
    int primary_party_result;
    uint8_t primary_party[DM1_V1_AMIGA_SAVE_F0435_PARTY_BYTES];
    int primary_party_receipt_result;
    Dm1V1AmigaSavePartyReceipt primary_party_receipt;
    int primary_queue_receipt_result;
    Dm1V1AmigaSaveRuntimeQueueReceipt primary_queue_receipt;
    int primary_event_queue_result;
    struct DM1_EventQueue_V1 primary_event_queue;
    int primary_runtime_party_result;
    struct PartyState_Compat primary_runtime_party;
    uint8_t *primary_bytes;
    size_t primary_size;
    int backup_f0435_result;
    Dm1V1AmigaSaveF0435Receipt backup_f0435;
} RealSaveDiskReceipt;

static int real_save_disk_visitor(const char *name, const uint8_t *bytes,
                                  size_t size, void *user_data) {
    RealSaveDiskReceipt *receipt = (RealSaveDiskReceipt *)user_data;
    if (!name || !bytes || !receipt) return -1;
    ++receipt->file_count;
    receipt->byte_count += size;
    printf("AMIGA-SAVE-DISK file=%s bytes=%zu\n", name, size);
    if (strcmp(name, "DMGAMEG.DAT") == 0) {
        receipt->primary_bytes = malloc(size);
        if (!receipt->primary_bytes) return -1;
        memcpy(receipt->primary_bytes, bytes, size);
        receipt->primary_size = size;
        receipt->primary_classified =
            dm1_v1_original_save_classify_bytes(bytes, size,
                                                &receipt->primary);
        printf("AMIGA-SAVE-DISK primary shape=%s readiness=%s format=%u "
               "platform=%u dungeon=%u checksum=%d reason=%s\n",
               dm1_v1_original_save_shape_name(receipt->primary.shape),
               dm1_v1_original_save_readiness_name(receipt->primary.readiness),
               (unsigned)receipt->primary.format_id,
               (unsigned)receipt->primary.platform,
               (unsigned)receipt->primary.dungeon_id,
               receipt->primary.header_checksum_ok,
               receipt->primary.reason);
        receipt->primary_f0435_result =
            dm1_v1_original_save_amiga_f0435_receipt_bytes(
                bytes, size, &receipt->primary_f0435);
        receipt->primary_global_result =
            dm1_v1_original_save_amiga_f0435_global_data_bytes(
                bytes, size, &receipt->primary_global, NULL);
        receipt->primary_party_result =
            dm1_v1_original_save_amiga_f0435_party_part_bytes(
                bytes, size, receipt->primary_party, NULL);
        receipt->primary_party_receipt_result =
            dm1_v1_original_save_amiga_f0435_party_receipt_bytes(
                bytes, size, &receipt->primary_party_receipt, NULL);
        receipt->primary_queue_receipt_result =
            dm1_v1_original_save_amiga_f0435_runtime_queue_receipt_bytes(
                bytes, size, &receipt->primary_queue_receipt, NULL);
        receipt->primary_event_queue_result =
            dm1_v1_original_save_amiga_f0435_materialize_event_queue_bytes(
                bytes, size, &receipt->primary_event_queue, NULL);
        receipt->primary_runtime_party_result =
            dm1_v1_original_save_amiga_f0435_materialize_party_bytes(
                bytes, size, &receipt->primary_runtime_party, NULL);
        printf("AMIGA-SAVE-DISK primary F0435=%s parts=%u body_end=%u "
               "trailing=%u time=%u party=%u pose=%d,%d,%d map=%d events=%u/%u groups=%u/%u "
               "tail=%d dungeon=%u+%u maps=%u columns=%u raw=%u checksum=%04x/%04x\n",
               dm1_v1_original_save_amiga_f0435_result_name(
                   receipt->primary_f0435_result),
               (unsigned)receipt->primary_f0435.parts_authenticated,
               (unsigned)receipt->primary_f0435.authenticated_body_end_offset,
               (unsigned)receipt->primary_f0435.trailing_source_byte_count,
               (unsigned)receipt->primary_f0435.game_time,
               (unsigned)receipt->primary_f0435.party_champion_count,
               (int)receipt->primary_f0435.party_map_x,
               (int)receipt->primary_f0435.party_map_y,
               (int)receipt->primary_f0435.party_direction,
               (int)receipt->primary_f0435.party_map_index,
               (unsigned)receipt->primary_f0435.event_count,
               (unsigned)receipt->primary_f0435.event_maximum_count,
               (unsigned)receipt->primary_f0435.current_active_group_count,
               (unsigned)receipt->primary_f0435.maximum_active_group_count,
               receipt->primary_f0435.tail_authenticated,
               (unsigned)receipt->primary_f0435.dungeon_offset,
               (unsigned)receipt->primary_f0435.dungeon_byte_count,
               (unsigned)receipt->primary_f0435.dungeon_map_count,
               (unsigned)receipt->primary_f0435.dungeon_column_count,
               (unsigned)receipt->primary_f0435.dungeon_raw_map_byte_count,
               (unsigned)receipt->primary_f0435.dungeon_expected_checksum,
               (unsigned)receipt->primary_f0435.dungeon_actual_checksum);
        if (receipt->primary_queue_receipt_result ==
            DM1_V1_AMIGA_SAVE_F0435_OK) {
            printf("AMIGA-SAVE-DISK queue first_event time=%u type=%u priority=%u pos=%u,%u cell=%u effect=%u\n",
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_map_time,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_type,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_priority,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_map_x,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_map_y,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_cell,
                   (unsigned)receipt->primary_queue_receipt.first_scheduled_effect);
        }
    } else if (strcmp(name, "DMGAMEG.BAK") == 0) {
        receipt->backup_f0435_result =
            dm1_v1_original_save_amiga_f0435_receipt_bytes(
                bytes, size, &receipt->backup_f0435);
        printf("AMIGA-SAVE-DISK backup F0435=%s parts=%u body_end=%u trailing=%u\n",
               dm1_v1_original_save_amiga_f0435_result_name(
                   receipt->backup_f0435_result),
               (unsigned)receipt->backup_f0435.parts_authenticated,
               (unsigned)receipt->backup_f0435.authenticated_body_end_offset,
               (unsigned)receipt->backup_f0435.trailing_source_byte_count);
    }
    return 0;
}

/* 68000 JSR d16(PC) is relative to the extension word (two bytes after the
 * opcode), not the end of its four-byte encoding. Keep this tiny decoder
 * local to the in-memory audit: it is a
 * structural receipt for the supplied executable, not a host emulator or a
 * substitute palette producer. */
static int m68k_jsr_pc_relative_target(const uint8_t *bytes, size_t size,
                                       size_t offset, size_t *out_target) {
    int displacement;
    long target;
    if (!bytes || !out_target || offset + 4u > size ||
        bytes[offset] != 0x4eu || bytes[offset + 1u] != 0xbau) {
        return 0;
    }
    displacement = ((int)bytes[offset + 2u] << 8) | bytes[offset + 3u];
    if ((displacement & 0x8000) != 0) displacement -= 0x10000;
    target = (long)offset + 2L + (long)displacement;
    if (target < 0L || (size_t)target >= size) return 0;
    *out_target = (size_t)target;
    return 1;
}

static int real_graphics_visitor(const char *name, const uint8_t *bytes,
                                 size_t size, void *user_data) {
    RealGraphicsReceipt *result = (RealGraphicsReceipt *)user_data;
    const char *disassembly = getenv("FIRESTAFF_DM1_AMIGA_DISASSEMBLY");
    if (!name || !bytes || !result) {
        return 1;
    }
    /* Amiga OCS COLOR00..COLOR31 live at 0xdff180..0xdff1be.  This optional
     * in-memory probe records the original executable's palette route; it
     * never materializes an ADF member.  DM 2.0 constructs Copper entries
     * with ADD.L #$00dff180,D0 rather than embedding MOVE.W #rgb,COLORxx. */
    if (disassembly && disassembly[0] && strcmp(name, "dm") == 0) {
        result->executable_found = 1;
        printf("AMIGA-DISASM dm bytes=%zu\n", size);
        for (size_t i = 0u; i + 10u <= size; ++i) {
            unsigned int register_offset;
            unsigned int rgb4;
            if (bytes[i] != 0x33u || bytes[i + 1u] != 0xfcu ||
                bytes[i + 4u] != 0x00u || bytes[i + 5u] != 0xdfu ||
                bytes[i + 6u] != 0xf1u || bytes[i + 7u] < 0x80u ||
                bytes[i + 7u] > 0xbeu || (bytes[i + 7u] & 1u) != 0u) {
                continue;
            }
            rgb4 = ((unsigned int)bytes[i + 2u] << 8) | bytes[i + 3u];
            register_offset = (unsigned int)bytes[i + 7u] - 0x80u;
            printf("AMIGA-DISASM move.w #$%03x,COLOR%u @0x%zx\n",
                   rgb4 & 0xfffu, register_offset / 2u, i);
            ++result->immediate_color_writes;
        }
        /* The dynamic producer begins by copying the saved source table
         * (-0x204c(A4)) to the 16-word working table (-0x2048(A4)).  Its
         * three RGB4 component loops then update that working table before
         * the original code calls the Copper builder eight times. */
        for (size_t i = 0u; i + 30u <= size; ++i) {
            static const uint8_t fade_producer_prefix[] = {
                0x4e, 0x55, 0x00, 0x00, 0x48, 0xe7, 0x0f, 0x20,
                0x41, 0xec, 0xdf, 0xb8, 0x24, 0x48, 0x7c, 0x00,
                0x30, 0x06, 0x48, 0xc0, 0xe3, 0x80, 0x20, 0x6c,
                0xdf, 0xb4, 0x32, 0x06, 0x48, 0xc1
            };
            if (memcmp(bytes + i, fade_producer_prefix,
                       sizeof(fade_producer_prefix)) == 0) {
                ++result->copper_fade_producer_signatures;
                printf("AMIGA-DISASM RGB4 fade producer @0x%zx\n", i);
            }
        }
        for (size_t i = 0u; i + 6u <= size; ++i) {
            if (bytes[i + 0u] == 0xd0u && bytes[i + 1u] == 0xbcu &&
                bytes[i + 2u] == 0x00u && bytes[i + 3u] == 0xdfu &&
                bytes[i + 4u] == 0xf1u && bytes[i + 5u] == 0x80u) {
                printf("AMIGA-DISASM add.l #$00dff180,D0 @0x%zx\n", i);
                ++result->copper_color_base_writes;
            }
        }
        /* The builder's prologue transfers its caller's word-table pointer
         * from 12(A5), then its first loop reads 16 words from that table
         * before forming COLOR00..COLOR15 Copper addresses.  This is an
         * original dynamic gameplay-palette handoff, not a static palette
         * embedded in GRAPHICS.DAT or a legitimate PC-VGA fallback. */
        for (size_t i = 0u; i + 10u <= size; ++i) {
            if (bytes[i + 0u] == 0x4eu && bytes[i + 1u] == 0x55u &&
                bytes[i + 2u] == 0x00u && bytes[i + 3u] == 0x00u &&
                bytes[i + 4u] == 0x2fu && bytes[i + 5u] == 0x04u &&
                bytes[i + 6u] == 0x29u && bytes[i + 7u] == 0x6du &&
                bytes[i + 8u] == 0x00u && bytes[i + 9u] == 0x0cu) {
                printf("AMIGA-DISASM Copper caller palette handoff @0x%zx\n",
                       i);
                ++result->copper_caller_palette_handoffs;
                result->copper_builder_found = 1;
                result->copper_builder_offset = i;
            }
        }
        /* Resolve every PC-relative JSR that reaches the identified builder.
         * Matching a target, rather than an arbitrary four-byte pattern,
         * makes this an executable control-flow receipt and avoids treating
         * coincidental bytes in data as palette calls. */
        for (size_t i = 0u; i + 4u <= size; ++i) {
            size_t target = 0u;
            if (result->copper_builder_found &&
                m68k_jsr_pc_relative_target(bytes, size, i, &target) &&
                target == result->copper_builder_offset) {
                ++result->copper_builder_calls;
                printf("AMIGA-DISASM palette JSR @0x%zx -> @0x%zx\n",
                       i, target);
                if (i >= 8u && bytes[i - 8u] == 0x48u &&
                    bytes[i - 7u] == 0x6cu && bytes[i - 6u] == 0xdfu &&
                    bytes[i - 5u] == 0xb8u && bytes[i - 4u] == 0x48u &&
                    bytes[i - 3u] == 0x6cu && bytes[i - 2u] == 0xdfu &&
                    bytes[i - 1u] == 0xb8u) {
                    ++result->copper_fade_builder_calls;
                }
            }
        }
        printf("AMIGA-DISASM COLOR immediate writes=%u, Copper COLOR base writes=%u, caller palette handoffs=%u, builder calls=%u, fade producer signatures=%u, fade builder calls=%u\n",
               result->immediate_color_writes,
               result->copper_color_base_writes,
               result->copper_caller_palette_handoffs,
               result->copper_builder_calls,
               result->copper_fade_producer_signatures,
               result->copper_fade_builder_calls);
    }
    if (strcmp(name, "graphics.dat") == 0) {
        result->found = 1;
        result->valid = dm1_v1_amiga_graphics_receipt(bytes, size,
                                                       &result->receipt) == 0;
        if (result->valid) {
            result->bytes = malloc(size);
            if (!result->bytes) return -1;
            memcpy(result->bytes, bytes, size);
            result->size = size;
        }
    } else if (strcmp(name, "swoosh") == 0) {
        result->swshBytes = malloc(size);
        if (!result->swshBytes) return -1;
        memcpy(result->swshBytes, bytes, size);
        result->swshSize = size;
    }
    return 0;
}

/* The supplied Amiga 2.0 preservation package is ZIP -> ZIP -> ADF. Read
 * its selected disk and GRAPHICS.DAT entirely in memory; no archive member
 * is materialized to the filesystem. */
static void test_real_amiga_v20_graphics_receipt(void) {
    const char *archive = getenv("FIRESTAFF_DM1_AMIGA_V20_ARCHIVE");
    uint8_t *inner = NULL;
    uint8_t *adf = NULL;
    size_t inner_size = 0U;
    size_t adf_size = 0U;
    FILE *stream;
    RealGraphicsReceipt result;

    if (!archive || !archive[0]) {
        printf("SKIP real_amiga_v20_graphics: archive not configured\n");
        return;
    }
    stream = fopen(archive, "rb");
    if (!stream) {
        printf("SKIP real_amiga_v20_graphics: archive unavailable\n");
        return;
    }
    fclose(stream);

    memset(&result, 0, sizeof(result));
    CHECK(firestaff_zip_extract_by_suffix(
              archive, "Dungeon Master v2.0 (1988)(FTL).zip", &inner,
              &inner_size) == 0,
          "real_outer_zip_member");
    if (!inner) return;
    CHECK(firestaff_zip_extract_memory_by_suffix(
              inner, inner_size, "Dungeon Master v2.0 (1988)(FTL).adf",
              &adf, &adf_size) == 0,
          "real_inner_adf_member");
    free(inner);
    if (!adf) return;
    CHECK(firestaff_amiga_adf_visit_ofs_files(adf, adf_size,
                                               real_graphics_visitor,
                                               &result) >= 0,
          "real_adf_visit");
    CHECK(dm1_v1_amiga_original_disk_check(adf, adf_size, 1) == 1,
          "real_amiga_f0906_f0907_original_disk_admission");
    free(adf);
    CHECK(result.found == 1, "real_graphics_found");
    CHECK(result.swshBytes != NULL, "real_amiga_swsh_found_in_selected_adf");
    if (result.swshBytes) {
        DM1_V1_AmigaSwshAssets swsh;
        DM1_V1_AmigaTitleF0437Receipt titleReceipt;
        uint8_t indexed[DM1_V1_AMIGA_SWSH_WIDTH * DM1_V1_AMIGA_SWSH_HEIGHT];
        char sampleMd5[33];
        unsigned int nonzero = 0u;
        unsigned int index;
        memset(&swsh, 0, sizeof(swsh));
        CHECK(dm1_v1_amiga_swsh_parse(result.swshBytes, result.swshSize,
                                       &swsh) == 1,
              "real_amiga_swsh_profile_parse");
        CHECK(swsh.executableMd5 &&
              strcmp(swsh.executableMd5,
                     "a0ffbcc7ae8cecac03128ddb32887ef4") == 0,
              "real_amiga_swsh_a20e_identity");
        CHECK(swsh.soundBytes == DM1_V1_AMIGA_SWSH_SOUND_BYTES &&
              m12_bytes_md5_hex(swsh.sound, swsh.soundBytes, sampleMd5) &&
              strcmp(sampleMd5, "bb658561be0147212191efdec286b44c") == 0,
              "real_amiga_swsh_source_sample");
        CHECK(dm1_v1_amiga_swsh_decode_logo(&swsh, indexed,
                                             sizeof(indexed)) == 1,
              "real_amiga_swsh_planar_decode");
        for (index = 0u; index < sizeof(indexed); ++index)
            nonzero += indexed[index] != 0u;
        CHECK(nonzero > 0u, "real_amiga_swsh_logo_has_source_pixels");
        {
            unsigned int waits = 0u;
            unsigned int colors = 0u;
            for (index = 0u; index < DM1_V1_AMIGA_SWSH_PALETTE_PAIRS;
                 ++index) {
                int paletteIndex = -2;
                unsigned int value = 0u;
                CHECK(dm1_v1_amiga_swsh_palette_event(
                          &swsh, index, &paletteIndex, &value) == 1,
                      "real_amiga_swsh_palette_event");
                if (paletteIndex == -1) waits += value;
                else ++colors;
            }
        CHECK(waits > 0u && colors > 0u,
                  "real_amiga_swsh_palette_timeline");
        }
        memset(&titleReceipt, 0, sizeof(titleReceipt));
        CHECK(dm1_v1_amiga_title_f0437_receipt(
                  result.bytes, result.size, result.swshBytes,
                  result.swshSize, &titleReceipt) == 1,
              "real_amiga_f0437_title_receipt");
        if (titleReceipt.valid) {
            unsigned int stepIndex;
            DM1_V1_AmigaTitleF0437ZoomStep step;
            CHECK(strcmp(titleReceipt.graphics_md5,
                         "6a2f135b53c2220f0251fa103e2a6e7e") == 0,
                  "real_amiga_f0437_graphics_identity");
            CHECK(strcmp(titleReceipt.executable_md5,
                         "a0ffbcc7ae8cecac03128ddb32887ef4") == 0,
                  "real_amiga_f0437_a20_executable_identity");
            CHECK(titleReceipt.c001_width == 320u &&
                      titleReceipt.c001_height == 200u &&
                      titleReceipt.presents_nonzero_pixels > 0u &&
                      titleReceipt.dungeon_nonzero_pixels > 0u &&
                      titleReceipt.master_nonzero_pixels > 0u,
                  "real_amiga_f0437_c001_source_regions");
            CHECK(titleReceipt.source_zoom_steps == 18u &&
                      titleReceipt.source_delay_ticks == 25u &&
                      titleReceipt.source_beam_wait_line == 152u,
                  "real_amiga_f0437_source_timing_facts");
            CHECK(titleReceipt.initial_palette[0] == 0x0004u &&
                      titleReceipt.presents_palette[15] == 0x0fffu &&
                      titleReceipt.zoom_palette[3] == 0x0a82u &&
                      titleReceipt.final_palette[10] == 0x0000u &&
                      titleReceipt.final_palette[12] == 0x0f00u,
                  "real_amiga_f0437_a20_rgb4_palette");
            CHECK(dm1_v1_amiga_title_f0437_zoom_step(
                      &titleReceipt, 0u, &step) == 1 &&
                      step.destination_x == 136u &&
                      step.destination_y == 74u &&
                      step.destination_width == 48u &&
                      step.destination_height == 12u &&
                      step.wait_for_beam_line == 152u,
                  "real_amiga_f0437_first_zoom_geometry");
            CHECK(dm1_v1_amiga_title_f0437_zoom_step(
                      &titleReceipt, 17u, &step) == 1 &&
                      step.destination_x == 0u &&
                      step.destination_y == 40u &&
                      step.destination_width == 320u &&
                      step.destination_height == 80u,
                  "real_amiga_f0437_final_zoom_geometry");
            for (stepIndex = 0u;
                 stepIndex < DM1_V1_AMIGA_TITLE_ZOOM_STEP_COUNT;
                 ++stepIndex) {
                CHECK(dm1_v1_amiga_title_f0437_zoom_step(
                          &titleReceipt, stepIndex, &step) == 1 &&
                          step.index == stepIndex &&
                          step.destination_width == 48u + stepIndex * 16u &&
                          step.destination_height == 12u + stepIndex * 4u,
                      "real_amiga_f0437_zoom_step_schedule");
            }
            CHECK(dm1_v1_amiga_title_f0437_zoom_step(
                      &titleReceipt, 18u, &step) == 0,
                  "real_amiga_f0437_zoom_bounds");
        }
    }
    if (getenv("FIRESTAFF_DM1_AMIGA_DISASSEMBLY")) {
        CHECK(result.executable_found == 1, "real_executable_found");
        CHECK(result.immediate_color_writes == 0u,
              "real_no_immediate_color_writes");
        CHECK(result.copper_color_base_writes == 4u,
              "real_copper_color_base_writes");
        CHECK(result.copper_caller_palette_handoffs == 1u,
              "real_copper_caller_palette_handoff");
        CHECK(result.copper_builder_found == 1,
              "real_copper_builder_found");
        CHECK(result.copper_builder_calls == 2u,
              "real_palette_jsrs_target_copper_builder");
        CHECK(result.copper_fade_producer_signatures == 1u,
              "real_rgb4_fade_producer_signature");
        CHECK(result.copper_fade_builder_calls == 1u,
              "real_rgb4_fade_producer_calls_builder");
    }
    CHECK(result.valid == 1, "real_graphics_receipt");
    if (!result.valid) return;
    CHECK(result.receipt.is_amiga == 1, "real_graphics_is_amiga");
    CHECK(result.receipt.graphic_count == DM1_AMIGA_GRAPHICS_EXPECTED_COUNT,
          "real_graphics_count");
    CHECK(result.receipt.lang == DM1_AMIGA_LANG_EN, "real_graphics_lang_en");
    CHECK(result.receipt.version == DM1_AMIGA_VER_2_0,
          "real_graphics_version_v20");
    {
        uint8_t pixels[640u * 400u];
        uint16_t width = 0u, height = 0u;
        size_t index;
        unsigned int nonzero = 0u;
        CHECK(dm1_v1_amiga_graphics_decode(result.bytes, result.size, 0u,
                                            pixels, sizeof(pixels),
                                            &width, &height) == 1,
              "real_item_000_decode");
        CHECK(width > 0u && height > 0u && width <= 640u && height <= 400u,
              "real_item_000_dimensions");
        for (index = 0u; index < (size_t)width * height; ++index)
            nonzero += pixels[index] != 0u;
        CHECK(nonzero > 0u, "real_item_000_source_pixels");
    }
    free(result.bytes);
    free(result.swshBytes);
}

/* The supplied preservation archive also retains original save-disk ADFs.
 * Inspect the unmodified ordinary save disk in RAM before treating a saved
 * game as a gameplay capture.  A populated file system is useful provenance;
 * it is not, by itself, proof of the Copper palette active on a particular
 * frame. */
static void test_real_amiga_v20_save_disk_receipt(void) {
    const char *archive = getenv("FIRESTAFF_DM1_AMIGA_V20_ARCHIVE");
    static const char save_zip[] =
        "Dungeon Master v2.0 (1988)(FTL)[save disk].zip";
    static const char save_adf[] =
        "Dungeon Master v2.0 (1988)(FTL)[save disk].adf";
    uint8_t *inner = NULL;
    uint8_t *adf = NULL;
    size_t inner_size = 0u;
    size_t adf_size = 0u;
    RealSaveDiskReceipt receipt;
    M11_GameViewState backup_view;
    char backup_virtual_save_path[1024];
    const char backup_only_adf_path[] = "dm1-amiga-backup-only-test.adf";
    char backup_only_save_path[256];
    int backup_used = 0;
    int primary_name_changed = 0;
    FILE *backup_only_stream;
    size_t block_number;
    FILE *stream;

    if (!archive || !archive[0]) {
        printf("SKIP real_amiga_v20_save_disk: archive not configured\n");
        return;
    }
    stream = fopen(archive, "rb");
    if (!stream) {
        printf("SKIP real_amiga_v20_save_disk: archive unavailable\n");
        return;
    }
    fclose(stream);
    memset(&receipt, 0, sizeof(receipt));
    CHECK(firestaff_zip_extract_by_name(archive, save_zip, &inner,
                                        &inner_size) == 0,
          "real_save_outer_zip_member");
    if (!inner) return;
    CHECK(firestaff_zip_extract_memory_by_suffix(inner, inner_size, save_adf,
                                                 &adf, &adf_size) == 0,
          "real_save_inner_adf_member");
    free(inner);
    if (!adf) return;
    CHECK(adf_size == 901120u, "real_save_adf_size");
    CHECK(firestaff_amiga_adf_visit_ofs_files(adf, adf_size,
                                              real_save_disk_visitor,
                                              &receipt) >= 0,
          "real_save_adf_visit");
    printf("AMIGA-SAVE-DISK files=%u payload_bytes=%zu\n",
           receipt.file_count, receipt.byte_count);
    CHECK(receipt.file_count == 2u && receipt.byte_count == 98004u,
          "real_save_disk_expected_file_set");
    CHECK(receipt.primary_classified == 1,
          "real_save_primary_classified");
    CHECK(receipt.primary.header_checksum_ok == 1,
          "real_save_primary_header_checksum");
    CHECK(receipt.primary.shape == DM1_ORIGINAL_SAVE_SHAPE_ORIGINAL_COMPAT_FAMILY,
          "real_save_primary_compat_family");
    CHECK(receipt.primary_f0435_result == DM1_V1_AMIGA_SAVE_F0435_OK,
          "real_save_primary_f0435_body");
    CHECK(receipt.primary_global_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_global.game_time == receipt.primary_f0435.game_time &&
          receipt.primary_global.party_champion_count ==
              receipt.primary_f0435.party_champion_count &&
          receipt.primary_global.party_map_x == receipt.primary_f0435.party_map_x &&
          receipt.primary_global.party_map_y == receipt.primary_f0435.party_map_y &&
          receipt.primary_global.party_direction ==
              receipt.primary_f0435.party_direction &&
          receipt.primary_global.party_map_index ==
              receipt.primary_f0435.party_map_index &&
          receipt.primary_global.event_count == receipt.primary_f0435.event_count &&
          receipt.primary_global.event_maximum_count ==
              receipt.primary_f0435.event_maximum_count,
          "real_save_primary_plaintext_global_matches_authenticated_receipt");
    CHECK(receipt.primary_party_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_party[0] != 0u,
          "real_save_primary_plaintext_amiga_c2_party_part");
    CHECK(receipt.primary_party_receipt_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_party_receipt.champions[0].direction <= 3u &&
          receipt.primary_party_receipt.champions[0].health_current <=
              receipt.primary_party_receipt.champions[0].health_maximum &&
          receipt.primary_party_receipt.champions[0].stamina_current <=
              receipt.primary_party_receipt.champions[0].stamina_maximum &&
          receipt.primary_party_receipt.champions[0].mana_current <=
              receipt.primary_party_receipt.champions[0].mana_maximum,
          "real_save_primary_a20_c2_champion_receipt");
    CHECK(receipt.primary_queue_receipt_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_queue_receipt.timeline_membership_valid == 1 &&
          receipt.primary_queue_receipt.active_group_capacity ==
              receipt.primary_f0435.maximum_active_group_count &&
          receipt.primary_queue_receipt.event_capacity ==
              receipt.primary_f0435.event_maximum_count &&
          receipt.primary_queue_receipt.scheduled_event_count ==
              receipt.primary_f0435.event_count,
          "real_save_primary_a20_c1_c3_c4_queue_receipt");
    CHECK(receipt.primary_event_queue_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_event_queue.gameTick == receipt.primary_f0435.game_time &&
          receipt.primary_event_queue.eventCount == receipt.primary_f0435.event_count &&
          receipt.primary_event_queue.timeline[0] < receipt.primary_f0435.event_maximum_count &&
          receipt.primary_event_queue.events[receipt.primary_event_queue.timeline[0]].type ==
              DM1_EVENT_WATCHDOG,
          "real_save_primary_a20_c3_c4_materializes_native_watchdog_queue");
    CHECK(receipt.primary_runtime_party_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.primary_runtime_party.championCount ==
              receipt.primary_f0435.party_champion_count &&
          receipt.primary_runtime_party.mapX == receipt.primary_f0435.party_map_x &&
          receipt.primary_runtime_party.mapY == receipt.primary_f0435.party_map_y &&
          receipt.primary_runtime_party.direction == receipt.primary_f0435.party_direction &&
          receipt.primary_runtime_party.champions[0].present == 1 &&
          receipt.primary_runtime_party.champions[0].hp.current ==
              receipt.primary_party_receipt.champions[0].health_current,
          "real_save_primary_a20_c0_c2_materializes_native_party");
    CHECK(receipt.primary_f0435.header_authenticated == 1 &&
          receipt.primary_f0435.body_authenticated == 1 &&
          receipt.primary_f0435.tail_authenticated == 1 &&
          receipt.primary_f0435.parts_authenticated == 5u &&
          receipt.primary_f0435.portrait_byte_count == 1856u &&
          receipt.primary_f0435.dungeon_map_count == 14u &&
          receipt.primary_f0435.dungeon_column_count == 412u &&
          receipt.primary_f0435.dungeon_expected_checksum ==
              receipt.primary_f0435.dungeon_actual_checksum,
          "real_save_primary_f0435_and_f0434");
    {
        uint8_t *active_groups = NULL;
        uint8_t *events = NULL;
        size_t active_group_size = 0u;
        size_t event_size = 0u;
        active_groups = malloc(receipt.primary_f0435.part_byte_counts[1]);
        events = malloc(receipt.primary_f0435.part_byte_counts[3]);
        CHECK(dm1_v1_original_save_amiga_f0435_part_bytes(
                  receipt.primary_bytes, receipt.primary_size, 1u,
                  active_groups, receipt.primary_f0435.part_byte_counts[1],
                  &active_group_size, NULL) == DM1_V1_AMIGA_SAVE_F0435_OK &&
              active_group_size == receipt.primary_f0435.part_byte_counts[1] &&
              active_group_size == (size_t)receipt.primary_f0435.maximum_active_group_count * 16u,
              "real_save_primary_a20_c1_active_group_part");
        CHECK(dm1_v1_original_save_amiga_f0435_part_bytes(
                  receipt.primary_bytes, receipt.primary_size, 3u,
                  events, receipt.primary_f0435.part_byte_counts[3],
                  &event_size, NULL) == DM1_V1_AMIGA_SAVE_F0435_OK &&
              event_size == receipt.primary_f0435.part_byte_counts[3] &&
              event_size == (size_t)receipt.primary_f0435.event_maximum_count * 10u,
              "real_save_primary_a20_c3_event_part");
        free(active_groups);
        free(events);
    }
    {
        uint8_t *tail = NULL;
        size_t tail_size = 0u;
        struct DungeonDatState_Compat dungeon;
        struct DungeonThings_Compat things;
        struct GameWorld_Compat materialized_world;
        struct GameWorld_Compat session_world;
        struct DM1_EventQueue_V1 session_queue;
        M11_GameViewState resumed_view;
        M11_GameViewState archived_view;
        char virtual_save_path[ASSET_PATH_MAX];
        size_t group_offset;
        size_t projectile_offset;
        memset(&dungeon, 0, sizeof(dungeon));
        memset(&things, 0, sizeof(things));
        memset(&materialized_world, 0, sizeof(materialized_world));
        memset(&session_world, 0, sizeof(session_world));
        memset(&session_queue, 0, sizeof(session_queue));
        memset(&resumed_view, 0, sizeof(resumed_view));
        memset(&archived_view, 0, sizeof(archived_view));
        if (receipt.primary_f0435.dungeon_byte_count != 0u)
            tail = malloc(receipt.primary_f0435.dungeon_byte_count);
        CHECK(dm1_v1_original_save_amiga_f0435_dungeon_tail_bytes(
                  receipt.primary_bytes, receipt.primary_size, tail,
                  receipt.primary_f0435.dungeon_byte_count, &tail_size, NULL) ==
                  DM1_V1_AMIGA_SAVE_F0435_OK &&
              tail_size == receipt.primary_f0435.dungeon_byte_count &&
              memcmp(tail, receipt.primary_bytes + receipt.primary_f0435.dungeon_offset,
                     tail_size) == 0,
              "real_save_primary_big_endian_dungeon_tail_copy");
        CHECK(F0505_DUNGEON_LoadTailBufferAmigaBE_Compat(
                  tail, (int)tail_size, &dungeon, &things) == 1 &&
              dungeon.header.mapCount == receipt.primary_f0435.dungeon_map_count &&
              dungeon.dungeonColumnCount == receipt.primary_f0435.dungeon_column_count &&
              things.squareFirstThingCount ==
                  receipt.primary_f0435.dungeon_square_first_thing_count &&
              dungeon.tilesLoaded == 1 && things.loaded == 1,
              "real_save_primary_f0434_amiga_be_runtime_reader");
        CHECK(dm1_v1_original_save_amiga_f0435_materialize_dungeon_world_bytes(
                  receipt.primary_bytes, receipt.primary_size,
                  &materialized_world, NULL) == DM1_V1_AMIGA_SAVE_F0435_OK &&
              materialized_world.ownsDungeon == 1 &&
              materialized_world.dungeon && materialized_world.things &&
              materialized_world.dungeon->originalSaveTailPristine == 1 &&
              materialized_world.dungeon->originalSaveTailByteCount ==
                  (int)tail_size &&
              memcmp(materialized_world.dungeon->originalSaveTailBytes, tail,
                     tail_size) == 0,
              "real_save_primary_amiga_handoff_materializes_pristine_world");
        CHECK(dm1_v1_original_save_amiga_f0435_materialize_session_bytes(
                  receipt.primary_bytes, receipt.primary_size, &session_world,
                  &session_queue, NULL) == DM1_V1_AMIGA_SAVE_F0435_OK &&
              session_world.ownsDungeon == 1 && session_world.dungeon &&
              session_world.things &&
              session_world.gameTick == receipt.primary_f0435.game_time &&
              session_world.party.championCount ==
                  receipt.primary_f0435.party_champion_count &&
              session_world.party.mapIndex == receipt.primary_f0435.party_map_index &&
              session_world.party.mapX == receipt.primary_f0435.party_map_x &&
              session_world.party.mapY == receipt.primary_f0435.party_map_y &&
              session_world.magic.magicalLightAmount ==
                  receipt.primary_party_receipt.magical_light_amount &&
              session_world.magic.event73CountThievesEye ==
                  receipt.primary_party_receipt.thieves_eye_count &&
              session_world.magic.event79CountFootprints ==
                  receipt.primary_party_receipt.footprints_count &&
              session_world.magic.event71CountInvisibility ==
                  receipt.primary_party_receipt.invisibility_count &&
              session_world.magic.partyShieldDefense ==
                  receipt.primary_party_receipt.shield_defense &&
              session_world.magic.fireShieldDefense ==
                  receipt.primary_party_receipt.fire_shield_defense &&
              session_world.magic.spellShieldDefense ==
                  receipt.primary_party_receipt.spell_shield_defense &&
              session_world.freezeLifeTicks ==
                  receipt.primary_party_receipt.freeze_life_ticks &&
              session_world.disabledMovementTicks ==
                  receipt.primary_global.disabled_movement_ticks &&
              session_world.projectileDisabledMovementTicks ==
                  receipt.primary_global.projectile_disabled_movement_ticks &&
              session_world.lastProjectileDisabledMovementDirection ==
                  receipt.primary_global.last_projectile_disabled_movement_direction &&
              session_world.lifecycle.gameTime == receipt.primary_f0435.game_time &&
              session_world.lifecycle.lastCreatureAttackTime ==
                  (uint32_t)receipt.primary_global.last_creature_attack_time &&
              session_world.lifecycle.status.partyShieldDefense ==
                  receipt.primary_party_receipt.shield_defense &&
              session_world.lifecycle.status.invisibilityCount ==
                  receipt.primary_party_receipt.invisibility_count &&
              session_world.timeline.count == receipt.primary_f0435.event_count &&
              session_world.timeline.events[0].kind == TIMELINE_EVENT_WATCHDOG &&
              session_world.timeline.events[0].fireAtTick == 300u &&
              session_queue.eventCount == receipt.primary_f0435.event_count &&
              session_queue.events[session_queue.timeline[0]].type ==
                  DM1_EVENT_WATCHDOG &&
              session_world.creatureAICount ==
                  receipt.primary_f0435.current_active_group_count &&
              session_world.pc34ActiveGroupSourceCount ==
                  receipt.primary_f0435.maximum_active_group_count,
              "real_save_primary_amiga_handoff_materializes_atomic_session_candidate");
        M11_GameView_Init(&resumed_view);
        resumed_view.active = 1;
        strcpy(resumed_view.sourceId, "dm1");
        /* The original A20 startup binds its selected GRAPHICS.DAT through
         * the big-endian Amiga legacy loader profile before F0435 can import
         * a save. Keep that authenticated target-profile gate in this
         * save-only unit path too. */
        resumed_view.assetLoader.legacyDm1 = 1;
        resumed_view.assetLoader.legacyBigEndian = 1;
        /* A started game has the program variable that a load keeps. */
        resumed_view.world.pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_BOOT_ZERO;
        CHECK(M11_GameView_LoadDm1OriginalAmigaSaveBytes(
                  &resumed_view, receipt.primary_bytes, receipt.primary_size,
                  "amiga-save-adf::DMGAMEG.DAT") == 1 &&
              resumed_view.world.gameTick == receipt.primary_f0435.game_time &&
              resumed_view.world.party.mapX == receipt.primary_f0435.party_map_x &&
              resumed_view.world.magic.magicalLightAmount ==
                  receipt.primary_party_receipt.magical_light_amount &&
              resumed_view.dm1ViewportRuntimeOrigin ==
                  DM1_V1_VIEWPORT_RUNTIME_ORIGIN_ORIGINAL_SAVE_AMIGA,
              "real_save_primary_amiga_m11_adopts_in_memory_session");
        resumed_view.candidateMirrorPanelActive = 1;
        CHECK(M11_GameView_LoadDm1OriginalAmigaSaveBytes(
                  &resumed_view, receipt.primary_bytes, receipt.primary_size,
                  "amiga-save-adf::DMGAMEG.DAT") == 0 &&
              resumed_view.world.gameTick == receipt.primary_f0435.game_time &&
              resumed_view.world.party.mapX == receipt.primary_f0435.party_map_x,
              "real_save_primary_amiga_m11_rejects_live_candidate_panel");
        M11_GameView_Shutdown(&resumed_view);
        /* Exercise the actual launch boundary too: outer ZIP -> save ZIP ->
         * ADF -> OFS member stays entirely in process memory and must reach
         * the Amiga session owner, never the PC34 file loader. */
        CHECK(snprintf(virtual_save_path, sizeof(virtual_save_path),
                       "%s::%s::%s::DMGAMEG.DAT", archive, save_zip,
                       save_adf) > 0 &&
                  strlen(virtual_save_path) < sizeof(virtual_save_path),
              "real_save_primary_virtual_path_fits");
        M11_GameView_Init(&archived_view);
        archived_view.active = 1;
        strcpy(archived_view.sourceId, "dm1");
        archived_view.assetLoader.legacyDm1 = 1;
        archived_view.assetLoader.legacyBigEndian = 1;
        /* A started game has the program variable that a load keeps. */
        archived_view.world.pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_BOOT_ZERO;
        CHECK(M11_GameView_LoadDm1SavePath(&archived_view, virtual_save_path,
                                           NULL) == 1 &&
              archived_view.world.gameTick ==
                  receipt.primary_f0435.game_time &&
              archived_view.world.party.mapX ==
                  receipt.primary_f0435.party_map_x &&
              archived_view.dm1ViewportRuntimeOrigin ==
                  DM1_V1_VIEWPORT_RUNTIME_ORIGIN_ORIGINAL_SAVE_AMIGA,
              "real_save_primary_amiga_m11_loads_nested_virtual_path");
        M11_GameView_Shutdown(&archived_view);
        group_offset = test_amiga_tail_thing_offset(tail, tail_size,
                                                     THING_TYPE_GROUP);
        projectile_offset = test_amiga_tail_thing_offset(
            tail, tail_size, THING_TYPE_PROJECTILE);
        CHECK(things.groupCount > 0 && group_offset != 0u &&
              group_offset + 6u <= tail_size && things.groups &&
              things.groups[0].creatureType == tail[group_offset + 4u] &&
              things.groups[0].cells == tail[group_offset + 5u],
              "real_save_primary_amiga_group_byte_fields_not_swapped");
        CHECK(things.projectileCount > 0 && projectile_offset != 0u &&
              projectile_offset + 6u <= tail_size && things.projectiles &&
              things.projectiles[0].kineticEnergy == tail[projectile_offset + 4u] &&
              things.projectiles[0].attack == tail[projectile_offset + 5u],
              "real_save_primary_amiga_projectile_byte_fields_not_swapped");
        F0504_DUNGEON_FreeThingData_Compat(&things);
        F0500_DUNGEON_FreeDatHeader_Compat(&dungeon);
        F0504_DUNGEON_FreeThingData_Compat(materialized_world.things);
        F0500_DUNGEON_FreeDatHeader_Compat(materialized_world.dungeon);
        free(materialized_world.things);
        free(materialized_world.dungeon);
        F0504_DUNGEON_FreeThingData_Compat(session_world.things);
        F0500_DUNGEON_FreeDatHeader_Compat(session_world.dungeon);
        free(session_world.things);
        free(session_world.dungeon);
        free(tail);
    }
    CHECK(receipt.backup_f0435_result == DM1_V1_AMIGA_SAVE_F0435_OK &&
          receipt.backup_f0435.parts_authenticated == 5u &&
          receipt.backup_f0435.tail_authenticated == 1 &&
          receipt.backup_f0435.dungeon_expected_checksum ==
              receipt.backup_f0435.dungeon_actual_checksum,
          "real_save_backup_f0435_and_f0434");
    CHECK(snprintf(backup_virtual_save_path,
                   sizeof(backup_virtual_save_path), "%s::%s::%s::DMGAMEG.BAK",
                   archive, save_zip, save_adf) > 0 &&
              strlen(backup_virtual_save_path) <
                  sizeof(backup_virtual_save_path),
          "real_save_backup_virtual_path_fits");
    M11_GameView_Init(&backup_view);
    backup_view.active = 1;
    strcpy(backup_view.sourceId, "dm1");
    backup_view.assetLoader.legacyDm1 = 1;
    backup_view.assetLoader.legacyBigEndian = 1;
    /* A started game has the program variable that a load keeps. */
    backup_view.world.pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_BOOT_ZERO;
    CHECK(M11_GameView_LoadDm1SavePath(&backup_view,
                                       backup_virtual_save_path,
                                       &backup_used) == 1 &&
              backup_used == 0 &&
              backup_view.world.gameTick ==
                  receipt.backup_f0435.game_time &&
              backup_view.dm1ViewportRuntimeOrigin ==
                  DM1_V1_VIEWPORT_RUNTIME_ORIGIN_ORIGINAL_SAVE_AMIGA,
          "real_save_backup_amiga_m11_loads_nested_virtual_path");
    M11_GameView_Shutdown(&backup_view);

    /* Derive a backup-only ADF test image from the original disk in memory:
     * rename only the primary DAT directory entry, preserving the authentic
     * BAK payload and every disk block. M11 then has to resolve DAT -> BAK. */
    for (block_number = 2U; block_number < adf_size / 512U;
         ++block_number) {
        uint8_t *block = adf + block_number * 512U;
        if (test_read_be32(block) == 2U &&
            test_read_be32(block + 4U) == (uint32_t)block_number &&
            test_read_be32(block + 508U) == UINT32_C(0xfffffffd) &&
            block[432U] == 11U &&
            memcmp(block + 433U, "DMGAMEG.DAT", 11U) == 0) {
            block[433U] = 'X';
            primary_name_changed = 1;
            break;
        }
    }
    CHECK(primary_name_changed,
          "real_save_backup_only_fixture_hides_primary_name");
    backup_only_stream = fopen(backup_only_adf_path, "wb");
    CHECK(backup_only_stream != NULL,
          "real_save_backup_only_fixture_open");
    if (backup_only_stream) {
        const int wrote = fwrite(adf, 1U, adf_size, backup_only_stream) ==
                          adf_size;
        const int closed = fclose(backup_only_stream) == 0;
        CHECK(wrote && closed, "real_save_backup_only_fixture_write");
        if (wrote && closed && primary_name_changed &&
            snprintf(backup_only_save_path, sizeof(backup_only_save_path),
                     "%s::DMGAMEG.DAT", backup_only_adf_path) > 0 &&
            strlen(backup_only_save_path) < sizeof(backup_only_save_path)) {
            M11_GameViewState backup_only_view;
            int automatic_backup_used = 0;
            M11_GameView_Init(&backup_only_view);
            backup_only_view.active = 1;
            strcpy(backup_only_view.sourceId, "dm1");
            backup_only_view.assetLoader.legacyDm1 = 1;
            backup_only_view.assetLoader.legacyBigEndian = 1;
            /* A started game has the program variable that a load keeps. */
            backup_only_view.world.pc34F0209CurrentGroupPhase = DM1_G0380_PHASE_BOOT_ZERO;
            CHECK(M11_GameView_LoadDm1SavePath(
                      &backup_only_view, backup_only_save_path,
                      &automatic_backup_used) == 1 &&
                      automatic_backup_used == 1 &&
                      backup_only_view.world.gameTick ==
                          receipt.backup_f0435.game_time &&
                      backup_only_view.dm1ViewportRuntimeOrigin ==
                          DM1_V1_VIEWPORT_RUNTIME_ORIGIN_ORIGINAL_SAVE_AMIGA,
                  "real_save_backup_only_amiga_m11_falls_back_to_bak");
            M11_GameView_Shutdown(&backup_only_view);
        }
    }
    remove(backup_only_adf_path);
    free(adf);
    free(receipt.primary_bytes);
}

static void test_rebirth_bones_policy_catalog(void) {
    static const struct { const char *id; const char *md5; int policy; } rows[] = {
        {"fmtowns-en","c10c512f63461ebe79b5ac365115b61b",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"fmtowns-ja","edf47d7da5de8184604d6d80477ef01f",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"pc34-en","fa6b1aa29e191418713bf2cda93d962e",DM1_REBIRTH_BONES_RECLAIM},
        {"pc34-multi","f934d97e43e1ba6e5159839acbcd0611",DM1_REBIRTH_BONES_RECLAIM},
        {"st10a-en","b3cfd84e44cdf07ce2eeba47e87f772b",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"st10b-en","7eee396993745e8af212f44d75ff6c1a",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"st11-en","5095a13692702235d2e74f6b2b1367a9",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"st12-en","9ce2eaf7a9e78620e3f17594437caffa",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"st12-de","2bdc5f431f84c0ece738f54dbd787c3b",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"st13-fr","0d7af44dd14f383464288abdcec76afc",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"amiga20-en","6a2f135b53c2220f0251fa103e2a6e7e",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"amiga20-fr","dd373954b3fb127db7387946131ea322",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"amiga20-de","0679e39da9dcc2e855cb33c6c64ddcb5",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"amiga21-en","b35931b55db649a1bd2d415b61b29801",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"amiga36-multi","7f9458e4a3972d06e649a6fa85a7f34b",DM1_REBIRTH_BONES_RECLAIM},
        {"amiga-demo-en","491ca939f9abb33ceeb26619b841fe91",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"iigs20-en","1045a36952e64eb2bc7b4c7b2965b112",DM1_REBIRTH_BONES_PRESERVE_ORPHAN},
        {"iigs21-en","1045a36952e64eb2bc7b4c7b2965b112",DM1_REBIRTH_BONES_PRESERVE_ORPHAN}
    };
    size_t i;
    CHECK(M12_AssetStatus_GetVersionCount("dm1") == sizeof(rows)/sizeof(rows[0]),
          "rebirth_bones_policy_covers_complete_supported_dm1_catalog");
    for (i = 0; i < sizeof(rows)/sizeof(rows[0]); ++i) {
        const int catalog_index = M12_AssetStatus_FindVersionIndex("dm1", rows[i].id);
        const char *catalog_md5 = catalog_index >= 0
            ? M12_AssetStatus_GetVersionSourceMd5("dm1", (size_t)catalog_index) : NULL;
        CHECK(catalog_md5 && strcmp(catalog_md5, rows[i].md5) == 0 &&
                  DM1_V1_RebirthBonesPolicyFromGraphicsMd5(catalog_md5) == rows[i].policy,
              "rebirth_bones_policy_matches_catalog_edition_and_media346");
    }
    CHECK(DM1_V1_RebirthBonesPolicyFromGraphicsMd5(NULL) == DM1_REBIRTH_BONES_UNBOUND &&
              DM1_V1_RebirthBonesPolicyFromGraphicsMd5("unknown") == DM1_REBIRTH_BONES_UNBOUND,
          "rebirth_bones_policy_unknown_identity_is_explicitly_unbound");
    {
        struct GameWorld_Compat *live = (struct GameWorld_Compat *)calloc(1, sizeof(*live));
        struct GameWorld_Compat *loaded = (struct GameWorld_Compat *)calloc(1, sizeof(*loaded));
        unsigned char *preserved = NULL, *reclaimed = NULL;
        int bytes = 0, written = 0, written_again = 0;
        int initialized = 0;
        CHECK(live && loaded, "rebirth_bones_policy_native_fixture_allocates");
        if (live && loaded) initialized = F0881_WORLD_InitDefault_Compat(live, 123u);
        CHECK(initialized, "rebirth_bones_policy_native_fixture_initializes");
        if (initialized) {
            bytes = F0899_WORLD_SerializedSize_Compat(live);
            preserved = (unsigned char *)malloc((size_t)bytes);
            reclaimed = (unsigned char *)malloc((size_t)bytes);
            live->dm1RebirthBonesPolicy = DM1_REBIRTH_BONES_PRESERVE_ORPHAN;
            CHECK(preserved && reclaimed && F0897_WORLD_Serialize_Compat(live, preserved, bytes, &written),
                  "rebirth_bones_policy_native_fixture_serializes");
            live->dm1RebirthBonesPolicy = DM1_REBIRTH_BONES_RECLAIM;
            CHECK(preserved && reclaimed && F0897_WORLD_Serialize_Compat(live, reclaimed, bytes, &written_again) &&
                      written == written_again && memcmp(preserved, reclaimed, (size_t)written) == 0,
                  "rebirth_bones_policy_never_changes_native_save_bytes");
            CHECK(reclaimed && F0898_WORLD_Deserialize_Compat(loaded, reclaimed, written_again, NULL) &&
                      loaded->dm1RebirthBonesPolicy == DM1_REBIRTH_BONES_UNBOUND,
                  "rebirth_bones_policy_native_wire_does_not_invent_source_identity");
            CHECK(dm1_v1_original_save_pc34_handoff_adopt_runtime_world(live, loaded) ==
                      DM1_ORIGINAL_SAVE_PC34_HANDOFF_OK &&
                      live->dm1RebirthBonesPolicy == DM1_REBIRTH_BONES_RECLAIM,
                  "rebirth_bones_policy_native_adoption_retains_authenticated_runtime_config");
        }
        if (live) F0883_WORLD_Free_Compat(live);
        if (loaded) F0883_WORLD_Free_Compat(loaded);
        free(preserved); free(reclaimed); free(live); free(loaded);
    }
}

static int test_atari_c3_event_precedes(const uint8_t *events,
                                       unsigned int index_a,
                                       unsigned int index_b) {
    const uint8_t *a = events + (size_t)index_a *
        DM1_V1_ATARI_SAVE_EVENT_BYTES;
    const uint8_t *b = events + (size_t)index_b *
        DM1_V1_ATARI_SAVE_EVENT_BYTES;
    const uint32_t time_a = test_read_be32(a) & UINT32_C(0x00ffffff);
    const uint32_t time_b = test_read_be32(b) & UINT32_C(0x00ffffff);
    const uint16_t order_a = (uint16_t)(((uint16_t)a[4u] << 8u) | a[5u]);
    const uint16_t order_b = (uint16_t)(((uint16_t)b[4u] << 8u) | b[5u]);
    if (time_a != time_b) return time_a < time_b;
    if (order_a != order_b) return order_a > order_b;
    return index_a <= index_b;
}

static void test_atari_c11_resume_sidecar(
    const uint8_t *bytes, size_t file_size,
    const Dm1V1AtariSaveF0435Receipt *receipt,
    const struct DM1_EventQueue_V1 *source_queue,
    const Dm1V1AtariSavePartyReceipt *source_party,
    uint8_t event_type, int light_power) {
    uint8_t *save = NULL;
    uint8_t *plain_party = NULL;
    uint8_t *plain_events = NULL;
    uint8_t *plain_heap = NULL;
    uint8_t decoded_header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
    uint16_t party_key;
    uint16_t event_key;
    uint16_t heap_key;
    uint16_t heap_indices[DM1_EVENT_MAX_COUNT];
    const int counter_timer = event_type == DM1_EVENT_INVISIBILITY ||
        event_type == DM1_EVENT_THIEVES_EYE || event_type == DM1_EVENT_FOOTPRINTS;
    const int shield_timer = event_type == DM1_EVENT_CHAMPION_SHIELD ||
        event_type == DM1_EVENT_PARTY_SHIELD || event_type == DM1_EVENT_SPELLSHIELD ||
        event_type == DM1_EVENT_FIRESHIELD;
    const int square_timer = event_type == DM1_EVENT_PIT ||
        event_type == DM1_EVENT_TELEPORTER || event_type == DM1_EVENT_FAKEWALL;
    const int wanted_element = event_type == DM1_EVENT_PIT ? DUNGEON_ELEMENT_PIT :
        (event_type == DM1_EVENT_TELEPORTER ? DUNGEON_ELEMENT_TELEPORTER :
         (event_type == DM1_EVENT_FAKEWALL ? DUNGEON_ELEMENT_FAKEWALL : DUNGEON_ELEMENT_DOOR));
    const int door_timer = event_type == DM1_EVENT_DOOR_ANIMATION ||
        event_type == DM1_EVENT_DOOR_DESTRUCTION;
    int door_map = -1, door_x = -1, door_y = -1;
    const int rebirth_timer = event_type == DM1_EVENT_VI_ALTAR_REBIRTH;
    const int projectile_timer = event_type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS || event_type == DM1_EVENT_MOVE_PROJECTILE;
    const int explosion_timer = event_type == DM1_EVENT_EXPLOSION;
    const int rebirth_chain = rebirth_timer && light_power >= 2;
    const int flux_timer = event_type == DM1_EVENT_REMOVE_FLUXCAGE || explosion_timer || projectile_timer || rebirth_chain;
    int flux_slot = -1;
    int scroll_slot = -1;
    size_t scroll_offset = 0u;
    size_t flux_offset = 0u;
    uint16_t flux_next = THING_ENDOFLIST;
    const int move_timer = event_type == DM1_EVENT_MOVE_GROUP_SILENT || event_type == DM1_EVENT_MOVE_GROUP_AUDIBLE;
    int move_group = -1, move_sft = -1;
    uint16_t move_next = THING_ENDOFLIST;
    size_t move_sft_offset = 0u, move_group_offset = 0u;
    const int generator_timer = event_type == DM1_EVENT_ENABLE_GROUP_GENERATOR;
    int generator_sensor = -1;
    const int sound_timer = event_type == DM1_EVENT_PLAY_SOUND;
    const int light_timer = event_type == DM1_EVENT_LIGHT;
    int champion = (counter_timer || shield_timer || light_timer || door_timer || square_timer || sound_timer || generator_timer || move_timer || flux_timer || rebirth_timer) ? 0 : -1;
    if (rebirth_chain) champion = 1;
    int event_index = -1;
    unsigned int index;
    int loaded = 0;
    CHECK(bytes && receipt && source_queue && source_party &&
              source_queue->eventCount > 0,
          "atari_c11_fixture_has_source_components");
    if (!bytes || !receipt || !source_queue || !source_party ||
        source_queue->eventCount <= 0) return;
    for (index = 0u; index < receipt->party_champion_count; ++index) {
        if (event_type == DM1_EVENT_POISON_CHAMPION &&
            source_party->champions[index].poison_event_count == 0u &&
            source_party->champions[index].health_current > 1) {
            champion = (int)index;
            break;
        }
        if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION &&
            source_party->champions[index].enable_action_event_index >= 0) {
            const int referenced =
                source_party->champions[index].enable_action_event_index;
            if (referenced < source_queue->maxEvents &&
                source_queue->events[referenced].type ==
                    DM1_EVENT_ENABLE_CHAMPION_ACTION) {
                champion = (int)index;
                event_index = referenced;
                break;
            }
        }
        if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION && champion < 0 &&
            source_party->champions[index].enable_action_event_index == -1) {
            champion = (int)index;
        }
    }
    if (champion >= 0 && event_index < 0) {
        int heap_index;
        for (heap_index = source_queue->eventCount - 1; heap_index >= 0;
             --heap_index) {
            const int candidate = source_queue->timeline[heap_index];
            const uint8_t type = source_queue->events[candidate].type;
            if (type != DM1_EVENT_ENABLE_CHAMPION_ACTION &&
                type != DM1_EVENT_HIDE_DAMAGE_RECEIVED &&
                type != DM1_EVENT_POISON_CHAMPION &&
                type != DM1_EVENT_NONE) {
                event_index = candidate;
                break;
            }
        }
    }
    CHECK(champion >= 0 && event_index >= 0,
          "atari_c11_fixture_finds_unowned_champion_and_live_event");
    if (champion < 0 || event_index < 0) return;
    save = (uint8_t *)malloc(file_size);
    plain_party = (uint8_t *)malloc(receipt->part_byte_counts[2u]);
    plain_events = (uint8_t *)malloc(receipt->part_byte_counts[3u]);
    plain_heap = (uint8_t *)malloc(receipt->part_byte_counts[4u]);
    CHECK(save && plain_party && plain_events && plain_heap,
          "atari_c11_fixture_allocates_authenticated_parts");
    if (!save || !plain_party || !plain_events || !plain_heap) goto cleanup;
    if (door_timer || square_timer || generator_timer || move_timer || flux_timer) {
        struct GameWorld_Compat door_world;
        int map;
        memset(&door_world, 0, sizeof(door_world));
        if (dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
                bytes, file_size, &door_world, NULL) == DM1_V1_ATARI_SAVE_OK) {
            for (map = 0; map < door_world.dungeon->header.mapCount && door_map < 0; ++map) {
                int x, y;
                for (x = 0; x < door_world.dungeon->maps[map].width && door_map < 0; ++x) {
                    for (y = 0; y < door_world.dungeon->maps[map].height; ++y) {
                        const unsigned char square = door_world.dungeon->tiles[map].squareData[
                            x * door_world.dungeon->maps[map].height + y];
                        if (flux_timer) {
                            const uint16_t first = F0511_DUNGEON_GetSquareFirstThing_Compat(door_world.dungeon, door_world.things, map, x, y);
                            int fi;
                            if ((square >> 5) != (rebirth_chain ? DUNGEON_ELEMENT_WALL : DUNGEON_ELEMENT_CORRIDOR) || !(square & DUNGEON_SQUARE_MASK_THING_LIST)) continue;
                            if (projectile_timer && (x + 1 >= door_world.dungeon->maps[map].width ||
                                (door_world.dungeon->tiles[map].squareData[(x + 1) * door_world.dungeon->maps[map].height + y] >> 5) != DUNGEON_ELEMENT_WALL)) continue;
                            for (fi = 0; fi < (rebirth_chain ? door_world.things->junkCount : (projectile_timer ? door_world.things->projectileCount : door_world.things->explosionCount)) && fi < 60; ++fi)
                                if ((rebirth_chain ? door_world.things->junks[fi].next : (projectile_timer ? door_world.things->projectiles[fi].next : door_world.things->explosions[fi].next)) == THING_NONE) { flux_slot = fi; break; }
                            if (flux_slot < 0) continue;
                            if (projectile_timer && light_power) {
                                for (fi = 0; fi < door_world.things->scrollCount; ++fi)
                                    if (door_world.things->scrolls[fi].next == THING_NONE) { scroll_slot = fi; break; }
                                if (scroll_slot < 0) continue;
                                scroll_offset = test_amiga_tail_thing_offset(bytes + receipt->dungeon_offset,
                                    receipt->dungeon_byte_count, THING_TYPE_SCROLL);
                            }
                            door_map = map; door_x = x; door_y = y;
                            move_sft = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(door_world.dungeon, map, x, y);
                            move_sft_offset = 44u + (size_t)door_world.dungeon->header.mapCount * 16u + (size_t)door_world.dungeon->dungeonColumnCount * 2u;
                            flux_offset = test_amiga_tail_thing_offset(bytes + receipt->dungeon_offset, receipt->dungeon_byte_count, rebirth_chain ? THING_TYPE_JUNK : (projectile_timer ? THING_TYPE_PROJECTILE : THING_TYPE_EXPLOSION));
                            flux_next = first;
                            break;
                        }
                        if (move_timer) {
                            uint16_t thing = F0511_DUNGEON_GetSquareFirstThing_Compat(door_world.dungeon, door_world.things, map, x, y);
                            if (map != receipt->party_map_index && (square >> 5) == DUNGEON_ELEMENT_CORRIDOR &&
                                THING_GET_TYPE(thing) == THING_TYPE_GROUP && THING_GET_INDEX(thing) < door_world.things->groupCount) {
                                uint16_t cursor = F0512_DUNGEON_GetThingNext_Compat(door_world.things, thing);
                                int extra_group = 0, safety = 0;
                                while (cursor != THING_NONE && cursor != THING_ENDOFLIST && safety++ < 64) {
                                    if (THING_GET_TYPE(cursor) == THING_TYPE_GROUP) extra_group = 1;
                                    cursor = F0512_DUNGEON_GetThingNext_Compat(door_world.things, cursor);
                                }
                                if (extra_group || safety >= 64) continue;
                                door_map = map; door_x = x; door_y = y;
                                move_group = THING_GET_INDEX(thing);
                                { int ci, allowed = 0;
                                  for(ci=0;ci<door_world.dungeon->maps[map].creatureTypeCount;ci++)
                                    if(door_world.dungeon->maps[map].allowedCreatureTypes[ci] == door_world.things->groups[move_group].creatureType) allowed = 1;
                                  if (!allowed) {door_map=-1; continue;}
                                }
                                move_sft = F0510_DUNGEON_GetSquareFirstThingIndex_Compat(door_world.dungeon, map, x, y);
                                move_next = F0512_DUNGEON_GetThingNext_Compat(door_world.things, thing);
                                move_sft_offset = 44u + (size_t)door_world.dungeon->header.mapCount * 16u +
                                    (size_t)door_world.dungeon->dungeonColumnCount * 2u;
                                move_group_offset = test_amiga_tail_thing_offset(bytes + receipt->dungeon_offset,
                                    receipt->dungeon_byte_count, THING_TYPE_GROUP);
                                break;
                            }
                            continue;
                        }
                        if (generator_timer) {
                            uint16_t thing = F0511_DUNGEON_GetSquareFirstThing_Compat(
                                door_world.dungeon, door_world.things, map, x, y);
                            int safety = 0;
                            while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
                                const int si = THING_GET_INDEX(thing);
                                if (THING_GET_TYPE(thing) == THING_TYPE_SENSOR &&
                                    si < door_world.things->sensorCount &&
                                    door_world.things->sensors[si].sensorType == RUNTIME_SENSOR_TYPE_DISABLED) {
                                    door_map = map; door_x = x; door_y = y;
                                    generator_sensor = si;
                                    break;
                                }
                                thing = F0512_DUNGEON_GetThingNext_Compat(door_world.things, thing);
                            }
                            if (door_map >= 0) break;
                            continue;
                        }
                        if ((square >> 5) == wanted_element && (square_timer || (square & 7u) == 4u)) {
                            door_map = map; door_x = x; door_y = y; break;
                        }
                    }
                }
            }
        }
        F0883_WORLD_Free_Compat(&door_world);
        CHECK(door_map >= 0, "atari_door_fixture_finds_authentic_closed_door");
        if (door_map < 0) goto cleanup;
    }
    memcpy(save, bytes, file_size);
    if (move_timer) {
        test_write_be16(save + receipt->dungeon_offset + move_sft_offset + (size_t)move_sft * 2u, move_next);
        test_write_be16(save + receipt->dungeon_offset + move_group_offset + (size_t)move_group * 16u, THING_ENDOFLIST);
    }
    if (rebirth_chain) {
        uint8_t *bones = save + receipt->dungeon_offset + flux_offset + (size_t)flux_slot * 4u;
        test_write_be16(save + receipt->dungeon_offset + move_sft_offset + (size_t)move_sft * 2u,
                       (uint16_t)((THING_TYPE_JUNK << 10u) | flux_slot));
        test_write_be16(bones, flux_next);
        test_write_be16(bones + 2u, (uint16_t)(0x0085u | ((uint16_t)(light_power == 3 ? 2 : champion) << 14u)));
    } else if (projectile_timer) {
        uint8_t *raw = save + receipt->dungeon_offset + flux_offset + (size_t)flux_slot * 8u;
        test_write_be16(save + receipt->dungeon_offset + move_sft_offset + (size_t)move_sft * 2u,
                       (uint16_t)((1u << 14u) | (THING_TYPE_PROJECTILE << 10u) | flux_slot));
        test_write_be16(raw, flux_next);
        test_write_be16(raw + 2u, light_power ? (uint16_t)((THING_TYPE_SCROLL << 10u) | scroll_slot) : 0xff80u);
        if (light_power) {
            /* Construct one source-shaped readable scroll in an unowned free
             * slot; never borrow a party/floor object's identity. */
            uint8_t *scroll = save + receipt->dungeon_offset + scroll_offset + (size_t)scroll_slot * 4u;
            test_write_be16(scroll, THING_ENDOFLIST);
            test_write_be16(scroll + 2u, 0u);
        }
        raw[4] = 32u; raw[5] = 64u;
        test_write_be16(raw + 6u, (uint16_t)event_index);
    } else if (flux_timer) {
        test_write_be16(save + receipt->dungeon_offset + move_sft_offset + (size_t)move_sft * 2u,
                       (uint16_t)((THING_TYPE_EXPLOSION << 10u) | flux_slot));
        test_write_be16(save + receipt->dungeon_offset + flux_offset + (size_t)flux_slot * 4u, flux_next);
        test_write_be16(save + receipt->dungeon_offset + flux_offset + (size_t)flux_slot * 4u + 2u, explosion_timer ? 0x8087u : 0x01b2u);
    }
    memcpy(plain_party, bytes + receipt->part_offsets[2u],
           receipt->part_byte_counts[2u]);
    memcpy(plain_events, bytes + receipt->part_offsets[3u],
           receipt->part_byte_counts[3u]);
    memcpy(plain_heap, bytes + receipt->part_offsets[4u],
           receipt->part_byte_counts[4u]);
    {
        const uint16_t header_key = test_read_be16(bytes + 20u);
        memcpy(decoded_header, bytes, sizeof(decoded_header));
        (void)test_atari_f0419_decode(decoded_header + 256u, 256u,
                                      header_key);
        party_key = test_read_be16(decoded_header + 310u + 2u * 2u);
        event_key = test_read_be16(decoded_header + 310u + 3u * 2u);
        heap_key = test_read_be16(decoded_header + 310u + 4u * 2u);
        (void)test_atari_f0419_decode(plain_party,
            receipt->part_byte_counts[2u], party_key);
        (void)test_atari_f0419_decode(plain_events,
            receipt->part_byte_counts[3u], event_key);
        (void)test_atari_f0419_decode(plain_heap,
            receipt->part_byte_counts[4u], heap_key);
    }
    {
        uint8_t *source_event = plain_events +
            (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES;
        const uint32_t time = (receipt->game_time + 2u) &
            UINT32_C(0x00ffffff);
        if (rebirth_timer) {
            test_write_be16(plain_party + (size_t)champion * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 52u, 0u);
        }
        if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION) {
            test_write_be16(plain_party +
                (size_t)champion * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 44u,
                (uint16_t)event_index);
        } else if (event_type == DM1_EVENT_POISON_CHAMPION) {
            plain_party[(size_t)champion *
                DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 42u] = 1u;
        }
        source_event[0] = (uint8_t)((receipt->party_map_index << 24u |
                                     time) >> 24u);
        source_event[1] = (uint8_t)((receipt->party_map_index << 24u |
                                     time) >> 16u);
        source_event[2] = (uint8_t)(time >> 8u);
        source_event[3] = (uint8_t)time;
        source_event[4] = event_type;
        if (counter_timer) {
            const size_t counter_offset = event_type == DM1_EVENT_INVISIBILITY
                ? 86u : (event_type == DM1_EVENT_THIEVES_EYE ? 2u : 3u);
            plain_party[4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + counter_offset] = 1u;
        }
        if (shield_timer) {
            /* Distinct BE values expose byte swapping and unrelated writes. */
            test_write_be16(plain_party + 274u, 600u);
            test_write_be16(plain_party + 4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 4u, 700u);
            test_write_be16(plain_party + 4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 6u, 800u);
            test_write_be16(plain_party + 4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 8u, 900u);
        }
        source_event[5] = counter_timer ? 0u : (uint8_t)champion;
        source_event[6] = shield_timer ? (event_type == DM1_EVENT_CHAMPION_SHIELD ? 0xfeu : 1u) : 0u;
        source_event[7] = shield_timer ? (event_type == DM1_EVENT_CHAMPION_SHIELD ? 0xfeu : 2u) : (event_type == DM1_EVENT_POISON_CHAMPION ? 2u : 0u);
        if (light_timer) {
            test_write_be16(source_event + 6u, (uint16_t)(int16_t)light_power);
            test_write_be16(plain_party + 4u * DM1_V1_ATARI_SAVE_CHAMPION_BYTES, 100u);
        }
        if (door_timer || square_timer || generator_timer || move_timer || flux_timer) {
            source_event[0] = (uint8_t)door_map;
            source_event[6] = (uint8_t)door_x;
            source_event[7] = (uint8_t)door_y;
        }
        source_event[8] = 0u;
        source_event[9] = square_timer ? DM1_EFFECT_SET : 0u;
        if (flux_timer) test_write_be16(source_event + 8u, (uint16_t)((THING_TYPE_EXPLOSION << 10u) | flux_slot));
        if (rebirth_timer) {
            source_event[0] = (uint8_t)(rebirth_chain ? door_map : receipt->party_map_index);
            source_event[6] = (uint8_t)(rebirth_chain ? door_x : receipt->party_map_x);
            source_event[7] = (uint8_t)(rebirth_chain ? door_y : receipt->party_map_y);
            source_event[8] = 0u;
            source_event[9] = (uint8_t)(rebirth_chain ? 2 : light_power);
        }
        if (projectile_timer) {
            test_write_be16(source_event + 6u, (uint16_t)((1u << 14u) | (THING_TYPE_PROJECTILE << 10u) | flux_slot));
            test_write_be16(source_event + 8u, (uint16_t)(door_x | (door_y << 5u) | (1u << 10u) | (1u << 12u)));
        }
        if (move_timer) test_write_be16(source_event + 8u, (uint16_t)((THING_TYPE_GROUP << 10u) | move_group));
        if (sound_timer) {
            int priority;
            (void)DM1_AtariSoundReceipt(light_power, &priority);
            source_event[5] = (uint8_t)priority;
            source_event[6] = 17u;
            source_event[7] = 19u;
            test_write_be16(source_event + 8u, (uint16_t)light_power);
        }
    }
    for (index = 0u; index < (unsigned int)source_queue->eventCount; ++index) {
        heap_indices[index] = source_queue->timeline[index];
    }
    /* Rebuild a valid min-heap from the source comparator after changing the
     * event time/type. A sorted array is a valid heap for this ordering. */
    for (index = 1u; index < (unsigned int)source_queue->eventCount; ++index) {
        const uint16_t value = heap_indices[index];
        unsigned int cursor = index;
        while (cursor > 0u && !test_atari_c3_event_precedes(
                   plain_events, heap_indices[cursor - 1u], value)) {
            heap_indices[cursor] = heap_indices[cursor - 1u];
            --cursor;
        }
        heap_indices[cursor] = value;
    }
    for (index = 0u; index < (unsigned int)source_queue->eventCount; ++index) {
        test_write_be16(plain_heap + (size_t)index * 2u, heap_indices[index]);
    }
    {
        int rewrite2 = test_atari_rewrite_part(save, file_size, receipt, 2u, plain_party);
        int rewrite3 = test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events);
        int rewrite4 = test_atari_rewrite_part(save, file_size, receipt, 4u, plain_heap);
        if (!rewrite2 || !rewrite3 || !rewrite4) {
            CHECK(0, "atari_c11_fixture_reauthenticates_c2_c3_c4");
            goto cleanup;
        }
    }
    CHECK(1, "atari_c11_fixture_reauthenticates_c2_c3_c4");
    {
        M11_GameViewState view;
        const uint8_t source_action_index = source_party->champions[champion].action_index;
        M11_GameView_Init(&view);
        view.active = 1;
        strcpy(view.sourceId, "dm1");
        view.assetLoader.atariStDm1 = 1;
        loaded = M11_GameView_LoadDm1OriginalAtariSaveBytes(
            &view, save, file_size, "synthetic-authenticated-atari-c11");
        if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION) {
            CHECK(loaded && view.world.timeline.count == source_queue->eventCount &&
                      view.actionEnableSlotOrdinal[champion] == 0u &&
                      view.actionDisabledTicks[champion] == 2u &&
                      view.actionDisabledIndex[champion] ==
                        (source_action_index < 44u ? source_action_index : 0xFFu),
                  "atari_c11_resume_restores_action_lock_sidecar");
        } else if (rebirth_timer) {
            CHECK(loaded && view.world.party.champions[champion].hp.current == 0,
                  "atari_c13_restores_dead_champion_and_pending_rebirth");
        } else if (projectile_timer) {
            CHECK(loaded && view.world.projectiles.entries[flux_slot].reserved3 == 1 &&
                      view.world.projectiles.entries[flux_slot].cell == 1 &&
                      view.world.projectiles.entries[flux_slot].direction == 1 &&
                      view.world.projectiles.entries[flux_slot].stepEnergy == 1 &&
                      view.world.projectiles.entries[flux_slot].projectileSubtype ==
                          (light_power ? PROJECTILE_SUBTYPE_KINETIC_ARROW : 0x80) &&
                      view.world.projectiles.entries[flux_slot].firstMoveGraceFlag ==
                          (event_type == DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS),
                  "atari_c48_c49_restores_reciprocal_projectile_motion_and_grace");
        } else if (flux_timer) {
            CHECK(loaded && view.world.things->explosions[flux_slot].type == (explosion_timer ? 7u : 50u),
                  "atari_c24_restores_authenticated_fluxcage_owner");
        } else if (move_timer) {
                CHECK(loaded, "atari_c60_c61_adopts_detached_raw_group");
        } else if (generator_timer) {
            CHECK(loaded && view.world.things->sensors[generator_sensor].sensorType == RUNTIME_SENSOR_TYPE_DISABLED,
                  "atari_c65_restores_disabled_sensor_owner");
        } else if (sound_timer) {
            int priority;
            const int semantic = DM1_AtariSoundReceipt(light_power, &priority);
            int found = 0, scan;
            for (scan = 0; scan < view.world.timeline.count; ++scan) {
                const struct TimelineEvent_Compat *live = &view.world.timeline.events[scan];
                if (live->kind == TIMELINE_EVENT_PLAY_SOUND && live->aux0 == semantic &&
                    live->aux1 == light_power && live->aux3 == DM1_ATARI_C20_RECEIPT &&
                    live->aux4 == priority && live->mapX == 17 && live->mapY == 19) {
                    unsigned char serialized[TIMELINE_EVENT_SERIALIZED_SIZE];
                    struct TimelineEvent_Compat restored;
                    memset(&restored, 0, sizeof(restored));
                    CHECK(F0725_TIMELINE_EventSerialize_Compat(live, serialized,
                              sizeof(serialized)) &&
                          F0726_TIMELINE_EventDeserialize_Compat(&restored,
                              serialized, sizeof(serialized)) &&
                          restored.aux0 == semantic && restored.aux1 == light_power &&
                          restored.aux2 == DM1_EVENT_PLAY_SOUND &&
                          restored.aux3 == DM1_ATARI_C20_RECEIPT &&
                          restored.aux4 == priority && restored.mapX == 17 &&
                          restored.mapY == 19 && restored.mapIndex == live->mapIndex &&
                          restored.fireAtTick == live->fireAtTick,
                          "atari_c20_serialization_preserves_native_identity");
                    found++;
                }
            }
            CHECK(loaded && found == 1, "atari_c20_restores_native_sound_receipt");
            CHECK((light_power == 4 && semantic == 4 && priority == 10) ||
                  (light_power == 3 && semantic == 23 && priority == 60),
                  "atari_c20_source_native_semantic_and_priority_constants");
        } else if (door_timer || square_timer) {
            CHECK(loaded && view.world.timeline.count == source_queue->eventCount,
                  "atari_door_timer_adopts_authenticated_door_owner");
        } else if (light_timer) {
            CHECK(loaded && view.world.magic.magicalLightAmount == 100,
                  "atari_c70_restores_signed_light_timer");
        } else if (shield_timer) {
            CHECK(loaded && view.world.lifecycle.champions[0].shieldDefense == 600 &&
                      view.world.magic.partyShieldDefense == 700 &&
                      view.world.magic.fireShieldDefense == 800 &&
                      view.world.magic.spellShieldDefense == 900,
                  "atari_shield_timer_restores_distinct_accumulators");
        } else if (counter_timer) {
            CHECK(loaded && (event_type == DM1_EVENT_INVISIBILITY
                      ? view.world.magic.event71CountInvisibility
                      : (event_type == DM1_EVENT_THIEVES_EYE
                          ? view.world.magic.event73CountThievesEye
                          : view.world.magic.event79CountFootprints)) == 1,
                  "atari_counter_timer_restores_saved_counter");
        } else {
            CHECK(loaded && view.world.timeline.count == source_queue->eventCount &&
                      view.world.lifecycle.champions[champion].poisonEventCount == 1u,
                  "atari_c75_resume_restores_poison_timer_owner");
        }
        if (loaded) {
            unsigned int tick;
            int explosion_party_health = 0;
            if (explosion_timer) {
                int ci;
                CHECK(F0003_WORLD_TransitionPartyMap_Compat(&view.world, door_map),
                      "atari_c25_damage_fixture_transitions_party_to_cloud_map");
                view.world.party.mapX = door_x;
                view.world.party.mapY = door_y;
                for (ci = 0; ci < view.world.party.championCount; ++ci)
                    explosion_party_health += view.world.party.champions[ci].hp.current;
            }
            int sound_emitted = 0;
            const int starting_health =
                view.world.party.champions[champion].hp.current;
            for (tick = 0u; tick < 3u; ++tick) {
                (void)M11_GameView_AdvanceIdleTick(&view);
                if (sound_timer || move_timer) {
                    int scan;
                    for (scan = 0; scan < view.lastTickResult.emissionCount; ++scan) {
                        const struct TickEmission_Compat *e = &view.lastTickResult.emissions[scan];
                        if (e->kind == EMIT_SOUND_REQUEST &&
                            ((sound_timer && e->payload[0] == DM1_AtariSoundReceipt(light_power, NULL) &&
                              e->payload[1] == 17 && e->payload[2] == 19 && e->payload[3] == receipt->party_map_index) ||
                             (move_timer && e->payload[0] == DM1_SND_BUZZ && e->payload[1] == door_x &&
                              e->payload[2] == door_y && e->payload[3] == door_map))) sound_emitted++;
                    }
                }
            }
            if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION) {
                CHECK(view.actionEnableSlotOrdinal[champion] == 0xFFu &&
                          view.actionDisabledTicks[champion] == 0u &&
                          view.actionDisabledIndex[champion] == 0xFFu,
                      "atari_c11_resume_dispatches_and_clears_action_lock");
            } else if (rebirth_timer) {
                if (rebirth_chain) {
                    CHECK(view.world.party.champions[champion].hp.current == 0,
                          "atari_c13_step_two_does_not_revive_early");
                    for (tick = 0u; tick < 7u; ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
                    if (light_power == 3) {
                        CHECK(view.world.party.champions[champion].hp.current == 0 &&
                                  F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon, view.world.things,
                                      door_map, door_x, door_y) == (uint16_t)((THING_TYPE_JUNK << 10u) | flux_slot),
                              "atari_c13_wrong_bones_owner_stops_chain_without_consumption");
                        M11_GameView_Shutdown(&view);
                        goto after_positive_view;
                    }
                    CHECK(F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon, view.world.things,
                              door_map, door_x, door_y) == flux_next,
                          "atari_c13_step_one_consumes_exact_bones_preserving_neighbor");
                    CHECK(view.world.dm1RebirthBonesPolicy == DM1_REBIRTH_BONES_PRESERVE_ORPHAN &&
                              view.world.things->junks[flux_slot].next == THING_ENDOFLIST &&
                              view.world.things->rawThingData[THING_TYPE_JUNK][flux_slot * 4u] == 0xfeu &&
                              view.world.things->rawThingData[THING_TYPE_JUNK][flux_slot * 4u + 1u] == 0xffu,
                          "atari_format_one_retains_source_bug025_orphan_bones_policy");
                }
                int maximum = source_party->champions[champion].health_maximum;
                int reduced = maximum - (maximum >> 6) - 1;
                if (reduced < 25) reduced = 25;
                CHECK(view.world.party.champions[champion].hp.maximum == reduced &&
                          view.world.party.champions[champion].hp.current == (reduced >> 1) &&
                          view.world.party.champions[champion].load == 0 &&
                          view.world.party.champions[champion].direction == view.world.party.direction,
                      "atari_c13_resume_applies_source_rebirth_health_and_party_state");
                {
                    const int facing = view.world.party.direction;
                    CHECK(M11_GameView_HandleInput(&view, M12_MENU_INPUT_TURN_LEFT) == M11_GAME_INPUT_REDRAW &&
                              view.world.party.direction == ((facing + 3) & 3) &&
                              view.world.party.champions[champion].hp.maximum == reduced,
                          "atari_c13_revival_keeps_movement_playable_without_double_rebirth");
                    if (rebirth_chain) {
                        int before = 0, after = 0, ji;
                        for (ji = 0; ji < view.world.things->junkCount; ++ji)
                            if (view.world.things->junks[ji].type == 5 && view.world.things->junks[ji].doNotDiscard &&
                                view.world.things->junks[ji].chargeCount == champion) before++;
                        CHECK(!(view.championDeathHandledMask & (1u << champion)),
                              "atari_c13_revived_champion_rearms_death_transition");
                        view.world.party.champions[champion].hp.current = 0;
                        M11_GameView_ProbeCheckPartyDeath(&view);
                        for (ji = 0; ji < view.world.things->junkCount; ++ji)
                            if (view.world.things->junks[ji].type == 5 && view.world.things->junks[ji].doNotDiscard &&
                                view.world.things->junks[ji].chargeCount == champion) after++;
                        CHECK(after == before + 1 && (view.championDeathHandledMask & (1u << champion)),
                              "atari_c13_second_death_creates_new_bones_despite_consumed_orphan");
                        M11_GameView_ProbeCheckPartyDeath(&view);
                        { int final = 0;
                          for (ji = 0; ji < view.world.things->junkCount; ++ji)
                              if (view.world.things->junks[ji].type == 5 && view.world.things->junks[ji].doNotDiscard &&
                                  view.world.things->junks[ji].chargeCount == champion) final++;
                          CHECK(final == after, "atari_c13_second_death_is_handled_once"); }
                    }
                }
            } else if (projectile_timer) {
                if (light_power) {
                    uint16_t thing = F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon, view.world.things, door_map, door_x, door_y);
                    int scrolls = 0, safety = 0;
                    while (thing != THING_NONE && thing != THING_ENDOFLIST && safety++ < 64) {
                        if (THING_GET_TYPE(thing) == THING_TYPE_SCROLL && THING_GET_INDEX(thing) == scroll_slot) scrolls++;
                        thing = F0512_DUNGEON_GetThingNext_Compat(view.world.things, thing);
                    }
                    CHECK(view.world.projectiles.entries[flux_slot].reserved3 == 0 &&
                              view.world.things->projectiles[flux_slot].next == THING_NONE &&
                              scrolls == 1 && view.world.explosions.count == 0,
                          "atari_c49_scroll_wall_impact_retires_c14_and_drops_exact_item");
                } else CHECK(view.world.projectiles.entries[flux_slot].reserved3 == 0 &&
                          view.world.things->projectiles[flux_slot].next == THING_NONE &&
                          view.world.explosions.count == 1 &&
                          view.world.explosions.entries[0].explosionType == C000_EXPLOSION_FIREBALL &&
                          view.world.explosions.entries[0].mapIndex == door_map &&
                          view.world.explosions.entries[0].mapX == door_x &&
                          view.world.explosions.entries[0].mapY == door_y &&
                          view.world.explosions.entries[0].attack == 32 &&
                          view.world.explosions.entries[0].reserved0 == 1,
                      "atari_c48_c49_wall_impact_retires_c14_and_creates_fireball");
            } else if (explosion_timer) {
                int continuation = 0, scan;
                const unsigned char attack = view.world.things->explosions[flux_slot].attack;
                for (scan = 0; scan < view.world.timeline.count; ++scan) {
                    const struct TimelineEvent_Compat *live = &view.world.timeline.events[scan];
                    if (live->kind == TIMELINE_EVENT_EXPLOSION_ADVANCE && live->aux1 == 7 &&
                        live->aux2 == attack && live->aux3 != 0 && live->aux4 == 0 &&
                        live->mapIndex == door_map && live->mapX == door_x && live->mapY == door_y)
                        continuation++;
                }
                CHECK(attack > 0u && attack < 128u && continuation == 1 &&
                          F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon, view.world.things,
                              door_map, door_x, door_y) == (uint16_t)((THING_TYPE_EXPLOSION << 10u) | flux_slot),
                      "atari_c25_poison_cloud_decays_and_retains_authenticated_continuation");
                { int ci, remaining_health = 0;
                  for (ci = 0; ci < view.world.party.championCount; ++ci)
                      remaining_health += view.world.party.champions[ci].hp.current;
                  CHECK(remaining_health < explosion_party_health,
                        "atari_c25_resumed_poison_cloud_applies_party_damage"); }
            } else if (flux_timer) {
                CHECK(view.world.things->explosions[flux_slot].next == THING_NONE &&
                          F0511_DUNGEON_GetSquareFirstThing_Compat(view.world.dungeon, view.world.things,
                              door_map, door_x, door_y) == flux_next,
                      "atari_c24_expiry_unlinks_exact_fluxcage_and_retains_neighbor");
            } else if (move_timer) {
                int map, x, y;
                CHECK(test_atari_find_group_square(&view.world, move_group, &map, &x, &y) &&
                          map == door_map && x == door_x && y == door_y,
                      "atari_c60_c61_inserts_detached_group_once");
                CHECK(sound_emitted == (event_type == DM1_EVENT_MOVE_GROUP_AUDIBLE ? 1 : 0),
                      "atari_c60_c61_preserves_audible_arrival_semantics");
            } else if (generator_timer) {
                CHECK(view.world.things->sensors[generator_sensor].sensorType == RUNTIME_SENSOR_TYPE_FLOOR_GROUP_GENERATOR,
                      "atari_c65_reenables_exact_disabled_sensor");
            } else if (sound_timer) {
                CHECK(sound_emitted == 1, "atari_c20_emits_exact_semantic_and_location_once");
            } else if (square_timer) {
                const int square_index = door_x * view.world.dungeon->maps[door_map].height + door_y;
                const unsigned char square = view.world.dungeon->tiles[door_map].squareData[square_index];
                CHECK((square >> 5) == wanted_element &&
                          (square & (event_type == DM1_EVENT_FAKEWALL ? 4u : 8u)) != 0u,
                      "atari_square_timer_sets_native_square_flag");
            } else if (door_timer) {
                const int square_index = door_x * view.world.dungeon->maps[door_map].height + door_y;
                const int state = view.world.dungeon->tiles[door_map].squareData[square_index] & 7u;
                CHECK(event_type == DM1_EVENT_DOOR_DESTRUCTION ? state == 5 : state < 4,
                      "atari_door_timer_mutates_authentic_door_state");
                if (event_type == DM1_EVENT_DOOR_ANIMATION) {
                    int continuation = 0;
                    int scan;
                    for (scan = 0; scan < view.world.timeline.count; ++scan) {
                        if (view.world.timeline.events[scan].kind == TIMELINE_EVENT_DOOR_ANIMATE &&
                            view.world.timeline.events[scan].mapIndex == door_map &&
                            view.world.timeline.events[scan].mapX == door_x &&
                            view.world.timeline.events[scan].mapY == door_y) continuation++;
                    }
                    CHECK(continuation == 1, "atari_c01_reschedules_door_animation");
                    for (tick = 0; tick < 8u; ++tick) (void)M11_GameView_AdvanceIdleTick(&view);
                    CHECK((view.world.dungeon->tiles[door_map].squareData[square_index] & 7u) == 0u,
                          "atari_c01_continuation_reaches_open_state");
                }

            } else if (light_timer) {
                int continuation = 0;
                int scan;
                for (scan = 0; scan < view.world.timeline.count; ++scan) {
                    const struct TimelineEvent_Compat *live = &view.world.timeline.events[scan];
                    if (live->kind == TIMELINE_EVENT_MAGIC_LIGHT_DECAY &&
                        live->aux0 == (light_power > 0 ? 1 : -1) &&
                        live->aux1 == DM1_EVENT_LIGHT) continuation++;
                }
                CHECK(continuation == 1 && (light_power > 0
                          ? view.world.magic.magicalLightAmount == 107
                          : view.world.magic.magicalLightAmount == 93),
                      "atari_c70_signed_decay_schedules_weaker_continuation");
            } else if (shield_timer) {
                CHECK(view.world.lifecycle.champions[0].shieldDefense ==
                          (event_type == DM1_EVENT_CHAMPION_SHIELD ? 858 : 600) &&
                      view.world.magic.partyShieldDefense ==
                          (event_type == DM1_EVENT_PARTY_SHIELD ? 442 : 700) &&
                      view.world.lifecycle.status.partyShieldDefense == view.world.magic.partyShieldDefense &&
                      view.world.magic.fireShieldDefense ==
                          (event_type == DM1_EVENT_FIRESHIELD ? 542 : 800) &&
                      view.world.lifecycle.status.partyFireShieldDefense == view.world.magic.fireShieldDefense &&
                      view.world.magic.spellShieldDefense ==
                          (event_type == DM1_EVENT_SPELLSHIELD ? 642 : 900) &&
                      view.world.lifecycle.status.partySpellShieldDefense == view.world.magic.spellShieldDefense,
                      "atari_shield_timer_subtracts_be_defense_from_only_owner");
            } else if (counter_timer) {
                CHECK((event_type == DM1_EVENT_INVISIBILITY
                          ? view.world.magic.event71CountInvisibility
                          : (event_type == DM1_EVENT_THIEVES_EYE
                              ? view.world.magic.event73CountThievesEye
                              : view.world.magic.event79CountFootprints)) == 0 &&
                      (event_type == DM1_EVENT_INVISIBILITY
                          ? view.world.lifecycle.status.invisibilityCount
                          : (event_type == DM1_EVENT_THIEVES_EYE
                              ? view.world.lifecycle.status.thievesEyeCount
                              : view.world.lifecycle.status.footprintsCount)) == 0,
                      "atari_counter_timer_expires_both_runtime_mirrors");
            } else {
                CHECK(view.world.party.champions[champion].hp.current ==
                          starting_health - 1 &&
                          view.world.lifecycle.champions[champion].poisonEventCount == 1u,
                      "atari_c75_resume_keeps_poison_chain_after_first_tick");
                for (tick = 0u; tick < 36u; ++tick) {
                    (void)M11_GameView_AdvanceIdleTick(&view);
                }
                CHECK(view.world.party.champions[champion].hp.current ==
                          starting_health - 2 &&
                          view.world.lifecycle.champions[champion].poisonEventCount == 0u,
                      "atari_c75_resume_applies_poison_and_drains_chain");
            }
        } else {
            CHECK(0, event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION
                ? "atari_c11_resume_dispatches_and_clears_action_lock"
                : "atari_c75_resume_applies_poison_and_drains_chain");
        }
        M11_GameView_Shutdown(&view);
    }
    if (event_type == DM1_EVENT_ENABLE_CHAMPION_ACTION) {
        struct GameWorld_Compat rejected_world;
        struct DM1_EventQueue_V1 rejected_queue;
        plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 5u] =
            (uint8_t)((champion + 1) % CHAMPION_MAX_PARTY);
        CHECK(test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events),
              "atari_c11_wrong_owner_reauthenticates_c3");
        memset(&rejected_world, 0xa5, sizeof(rejected_world));
        memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
        CHECK(dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                  save, file_size, &rejected_world, &rejected_queue, NULL) ==
                  DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                  ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                  ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
              "atari_c11_wrong_owner_rejects_transactionally");
    }
    if (rebirth_chain && light_power == 2) {
        int owner;
        for (owner = 0; owner < 4; ++owner) {
            M11_GameViewState owned;
            const uint16_t bones = (uint16_t)((THING_TYPE_JUNK << 10u) | flux_slot);
            int before = 0, after = 0, ji;
            M11_GameView_Init(&owned);
            owned.active = 1;
            strcpy(owned.sourceId, "dm1");
            owned.assetLoader.atariStDm1 = 1;
            CHECK(M11_GameView_LoadDm1OriginalAtariSaveBytes(&owned, save, file_size, "atari-owned-bones") == 1,
                  "atari_death_owned_bones_fixture_resumes");
            CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(owned.world.dungeon, owned.world.things,
                      bones, THING_NONE, door_map, door_x, door_y),
                  "atari_death_owned_bones_unlinks_source_wall");
            if (owner == 0) {
                owned.leaderHandThing = bones;
                owned.leaderHandObjectPresent = 1;
            } else if (owner == 1) {
                owned.world.party.champions[0].inventory[2] = bones;
            } else {
                const int chosen = owned.world.things->containerCount;
                struct DungeonContainer_Compat *containers = (struct DungeonContainer_Compat *)malloc(
                    (size_t)(chosen + 1) * sizeof(*containers));
                unsigned char *raw_containers = (unsigned char *)malloc((size_t)(chosen + 1) * 8u);
                CHECK(containers && raw_containers, "atari_death_owned_bones_allocates_synthetic_unowned_chest");
                if (containers && raw_containers) {
                    if (chosen > 0) {
                        memcpy(containers, owned.world.things->containers, (size_t)chosen * sizeof(*containers));
                        memcpy(raw_containers, owned.world.things->rawThingData[THING_TYPE_CONTAINER], (size_t)chosen * 8u);
                    }
                    free(owned.world.things->containers);
                    free(owned.world.things->rawThingData[THING_TYPE_CONTAINER]);
                    owned.world.things->containers = containers;
                    owned.world.things->rawThingData[THING_TYPE_CONTAINER] = raw_containers;
                    owned.world.things->containerCount = chosen + 1;
                    owned.world.things->thingCounts[THING_TYPE_CONTAINER] = chosen + 1;
                    memset(&containers[chosen], 0, sizeof(containers[chosen]));
                    memset(raw_containers + chosen * 8u, 0, 8u);
                    unsigned char *raw = owned.world.things->rawThingData[THING_TYPE_CONTAINER] + chosen * 8u;
                    owned.world.things->containers[chosen].next = THING_ENDOFLIST;
                    owned.world.things->containers[chosen].slot = bones;
                    raw[0] = 0xfeu; raw[1] = 0xffu;
                    raw[2] = (uint8_t)bones; raw[3] = (uint8_t)(bones >> 8u);
                    owned.world.party.champions[0].inventory[2] = (uint16_t)((THING_TYPE_CONTAINER << 10u) | chosen);
                    if (owner == 3) {
                        int slot;
                        owned.world.things->containers[chosen].slot = THING_ENDOFLIST;
                        raw[2] = 0xfeu; raw[3] = 0xffu;
                        owned.v1OpenChestSlotsValid = 1;
                        owned.v1OpenChestSlotsOwner = (uint16_t)((THING_TYPE_CONTAINER << 10u) | chosen);
                        for (slot = 0; slot < 8; ++slot) owned.v1OpenChestSlots[slot] = THING_NONE;
                        owned.v1OpenChestSlots[0] = bones;
                    }
                } else { free(containers); free(raw_containers); }
            }
            for (ji = 0; ji < owned.world.things->junkCount; ++ji)
                if (owned.world.things->junks[ji].type == 5 && owned.world.things->junks[ji].doNotDiscard &&
                    owned.world.things->junks[ji].chargeCount == champion) before++;
            M11_GameView_ProbeCheckPartyDeath(&owned);
            for (ji = 0; ji < owned.world.things->junkCount; ++ji)
                if (owned.world.things->junks[ji].type == 5 && owned.world.things->junks[ji].doNotDiscard &&
                    owned.world.things->junks[ji].chargeCount == champion) after++;
            CHECK(after == before && (owned.championDeathHandledMask & (1u << champion)),
                  "atari_death_preserves_live_bones_in_hand_inventory_or_chest");
            M11_GameView_Shutdown(&owned);
        }
    }
after_positive_view:
    if (rebirth_timer && !rebirth_chain) {
        uint8_t *invalid = (uint8_t *)malloc(file_size);
        int variant;
        CHECK(invalid != NULL, "atari_c13_invalid_fixture_allocates");
        if (invalid) for (variant = 0; variant < 3; ++variant) {
            struct GameWorld_Compat rejected_world;
            struct DM1_EventQueue_V1 rejected_queue;
            uint8_t *event = plain_events + (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES;
            int rejected;
            memcpy(invalid, save, file_size);
            event[5] = 0u; event[8] = 0u; event[9] = 0u;
            if (variant == 0) event[5] = CHAMPION_MAX_PARTY;
            if (variant == 1) event[8] = 4u;
            if (variant == 2) event[9] = 3u;
            CHECK(test_atari_rewrite_part(invalid, file_size, receipt, 3u, plain_events),
                  "atari_c13_invalid_owner_cell_or_step_reauthenticates_c3");
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid, file_size, &rejected_world, &rejected_queue, NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u,
                  "atari_c13_invalid_owner_cell_or_step_rejects_transactionally");
        }
        free(invalid);
    }
    if (projectile_timer) {
        uint8_t *invalid = (uint8_t *)malloc(file_size);
        int variant;
        CHECK(invalid != NULL, "atari_c48_c49_invalid_fixture_allocates");
        if (invalid) for (variant = 0; variant < 3; ++variant) {
            struct GameWorld_Compat rejected_world;
            struct DM1_EventQueue_V1 rejected_queue;
            int rejected;
            memcpy(invalid, save, file_size);
            if (variant == 0) {
                test_write_be16(invalid + receipt->dungeon_offset + flux_offset + (size_t)flux_slot * 8u + 6u,
                                (uint16_t)(event_index + 1));
            } else {
                uint8_t *event = plain_events + (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES;
                test_write_be16(event + 6u, variant == 1 ? 0x1400u : (uint16_t)((1u << 14u) | (THING_TYPE_PROJECTILE << 10u) | flux_slot));
                if (variant == 2) test_write_be16(event + 8u, (uint16_t)(31u | (31u << 5u) | (1u << 10u) | (1u << 12u)));
                CHECK(test_atari_rewrite_part(invalid, file_size, receipt, 3u, plain_events),
                      "atari_c48_c49_invalid_slot_or_location_reauthenticates_c3");
            }
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid, file_size, &rejected_world, &rejected_queue, NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                      ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                  "atari_c48_c49_rejects_reciprocal_index_thing_or_location_mismatch");
        }
        free(invalid);
    }
    if (flux_timer && !projectile_timer && !rebirth_chain) {
        uint8_t *invalid = (uint8_t *)malloc(file_size);
        int variant;
        CHECK(invalid != NULL, "atari_c24_rejection_fixture_allocates");
        if (invalid) for (variant = 0; variant < 3; ++variant) {
            struct GameWorld_Compat rejected_world;
            struct DM1_EventQueue_V1 rejected_queue;
            uint8_t *event = plain_events + (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES;
            int rejected;
            memcpy(invalid, save, file_size);
            event[5] = 0u; event[6] = (uint8_t)door_x;
            test_write_be16(event + 8u, (uint16_t)((THING_TYPE_EXPLOSION << 10u) | flux_slot));
            if (variant == 0) event[5] = 1u;
            if (variant == 1) { const uint8_t high = event[8]; event[8] = event[9]; event[9] = high; }
            if (variant == 2) event[6] = 255u;
            CHECK(test_atari_rewrite_part(invalid, file_size, receipt, 3u, plain_events),
                  "atari_c24_invalid_owner_reauthenticates_c3");
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid, file_size, &rejected_world, &rejected_queue, NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                      ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                  "atari_c24_wrong_priority_endian_or_location_rejects_transactionally");
        }
        free(invalid);
    }
    if (move_timer) {
        M11_GameViewState retry_view;
        int bx = -1, by = -1, x, y, scan;
        uint16_t blocker = THING_NONE;
        uint8_t *retry_save = (uint8_t *)malloc(file_size);
        M11_GameView_Init(&retry_view);
        retry_view.active = 1;
        strcpy(retry_view.sourceId, "dm1");
        retry_view.assetLoader.atariStDm1 = 1;
        if (retry_save && M11_GameView_LoadDm1OriginalAtariSaveBytes(
                &retry_view, save, file_size, "atari-retry-owner-scan")) {
            for (x = 0; x < retry_view.world.dungeon->maps[door_map].width && bx < 0; ++x)
                for (y = 0; y < retry_view.world.dungeon->maps[door_map].height; ++y) {
                    const unsigned char square = retry_view.world.dungeon->tiles[door_map].squareData[
                        x * retry_view.world.dungeon->maps[door_map].height + y];
                    const uint16_t first = F0511_DUNGEON_GetSquareFirstThing_Compat(
                        retry_view.world.dungeon, retry_view.world.things, door_map, x, y);
                    if ((square >> 5) == DUNGEON_ELEMENT_CORRIDOR &&
                        THING_GET_TYPE(first) == THING_TYPE_GROUP && THING_GET_INDEX(first) != move_group) {
                        uint16_t cursor = F0512_DUNGEON_GetThingNext_Compat(retry_view.world.things, first);
                        int groups = 1, safety = 0, sensors = 0;
                        while (cursor != THING_NONE && cursor != THING_ENDOFLIST && safety++ < 64) {
                            if (THING_GET_TYPE(cursor) == THING_TYPE_GROUP) groups++;
                            if (THING_GET_TYPE(cursor) == THING_TYPE_SENSOR) sensors++;
                            cursor = F0512_DUNGEON_GetThingNext_Compat(retry_view.world.things, cursor);
                        }
                        if (groups != 1 || sensors != 0 || safety >= 64) continue;
                        bx = x; by = y; blocker = first; break;
                    }
                }
        }
        CHECK(bx >= 0, "atari_deferred_retry_finds_authentic_blocking_group");
        if (bx >= 0) {
            int loaded_retry;
            int buzzes = 0, retries = 0;
            int sft_count_before_unlink = 0;
            memcpy(retry_save, save, file_size);
            plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 6u] = (uint8_t)bx;
            plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 7u] = (uint8_t)by;
            CHECK(test_atari_rewrite_part(retry_save, file_size, receipt, 3u, plain_events),
                  "atari_deferred_retry_reauthenticates_c3");
            loaded_retry = M11_GameView_LoadDm1OriginalAtariSaveBytes(
                &retry_view, retry_save, file_size, "atari-blocked-retry");
            CHECK(loaded_retry, "atari_deferred_retry_loads_authenticated_fixture");
            for (scan = 0; scan < 3 && loaded_retry; ++scan) {
                int e;
                (void)M11_GameView_AdvanceIdleTick(&retry_view);
                for (e = 0; e < retry_view.lastTickResult.emissionCount; ++e)
                    if (retry_view.lastTickResult.emissions[e].kind == EMIT_SOUND_REQUEST &&
                        retry_view.lastTickResult.emissions[e].payload[0] == DM1_SND_BUZZ) buzzes++;
            }
            for (scan = 0; scan < retry_view.world.timeline.count; ++scan) {
                const struct TimelineEvent_Compat *live = &retry_view.world.timeline.events[scan];
                if (live->aux2 == event_type && live->aux0 == move_group &&
                    live->fireAtTick == receipt->game_time + 7u && live->mapX == bx && live->mapY == by) retries++;
            }
            CHECK(retries == 1 && buzzes == 0 && retry_view.world.things->groups[move_group].next == THING_ENDOFLIST,
                  "atari_deferred_blocked_arrival_retries_at_plus_five_without_buzz");
            sft_count_before_unlink = retry_view.world.things->squareFirstThingCount;
            CHECK(F0515_DUNGEON_UnlinkThingFromList_Compat(retry_view.world.dungeon,
                      retry_view.world.things, blocker, THING_NONE, door_map, bx, by),
                  "atari_deferred_retry_unblocks_via_source_unlink");
            CHECK(retry_view.world.things->squareFirstThingCount == sft_count_before_unlink &&
                      retry_view.world.things->squareFirstThings[sft_count_before_unlink - 1] == THING_NONE &&
                      !(retry_view.world.dungeon->tiles[door_map].squareData[
                          bx * retry_view.world.dungeon->maps[door_map].height + by] & DUNGEON_SQUARE_MASK_THING_LIST),
                  "atari_deferred_retry_unlink_compacts_empty_square_list");
            for (scan = 0; scan < 5; ++scan) {
                int e;
                (void)M11_GameView_AdvanceIdleTick(&retry_view);
                for (e = 0; e < retry_view.lastTickResult.emissionCount; ++e)
                    if (retry_view.lastTickResult.emissions[e].kind == EMIT_SOUND_REQUEST &&
                        retry_view.lastTickResult.emissions[e].payload[0] == DM1_SND_BUZZ) buzzes++;
            }
            { int map=-1, mx=-1, my=-1;
              CHECK(test_atari_find_group_square(&retry_view.world, move_group, &map, &mx, &my) &&
                        map == door_map && mx == bx && my == by &&
                        buzzes == (event_type == DM1_EVENT_MOVE_GROUP_AUDIBLE ? 1 : 0),
                    "atari_deferred_retry_inserts_once_after_unblock_with_source_audio"); }
            CHECK(retry_view.world.things->squareFirstThingCount == sft_count_before_unlink &&
                      (retry_view.world.dungeon->tiles[door_map].squareData[
                          bx * retry_view.world.dungeon->maps[door_map].height + by] & DUNGEON_SQUARE_MASK_THING_LIST) &&
                      F0511_DUNGEON_GetSquareFirstThing_Compat(retry_view.world.dungeon,
                          retry_view.world.things, door_map, bx, by) == (uint16_t)((THING_TYPE_GROUP << 10u) | move_group) &&
                      retry_view.world.things->groups[move_group].next == THING_ENDOFLIST &&
                      retry_view.world.things->rawThingData[4][move_group * 16u] == 0xfeu &&
                      retry_view.world.things->rawThingData[4][move_group * 16u + 1u] == 0xffu,
                  "atari_deferred_retry_inserts_compact_sft_and_raw_group_owner");
            plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 6u] = (uint8_t)door_x;
            plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 7u] = (uint8_t)door_y;
        }
        M11_GameView_Shutdown(&retry_view);
        free(retry_save);
    }
    if (move_timer) {
        uint8_t *invalid = (uint8_t *)malloc(file_size);
        int variant;
        CHECK(invalid != NULL, "atari_deferred_group_invalid_fixture_allocates");
        if (invalid) for (variant = 0; variant < 2; ++variant) {
            struct GameWorld_Compat rejected_world;
            struct DM1_EventQueue_V1 rejected_queue;
            int rejected;
            memcpy(invalid, save, file_size);
            if (variant == 0) {
                /* Restore the untouched linked source C04 and SFT; a saved
                 * C60/C61 must never insert that same group a second time. */
                memcpy(invalid + receipt->dungeon_offset, bytes + receipt->dungeon_offset,
                       receipt->dungeon_byte_count);
            } else {
                test_write_be16(plain_events + (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 8u, 0x1400u);
                CHECK(test_atari_rewrite_part(invalid, file_size, receipt, 3u, plain_events),
                      "atari_deferred_invalid_thing_reauthenticates_c3");
            }
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid, file_size, &rejected_world, &rejected_queue, NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u,
                  "atari_deferred_linked_or_invalid_group_rejects_transactionally");
        }
        free(invalid);
    }
    if (sound_timer) {
        int variant;
        for (variant = 0; variant < 2; ++variant) {
            M11_GameViewState forged;
            int scan, emitted = 0;
            M11_GameView_Init(&forged);
            forged.active = 1;
            strcpy(forged.sourceId, "dm1");
            forged.assetLoader.atariStDm1 = 1;
            CHECK(M11_GameView_LoadDm1OriginalAtariSaveBytes(
                      &forged, save, file_size, "forged-atari-c20") == 1,
                  "atari_c20_forged_receipt_fixture_loads");
            for (scan = 0; scan < forged.world.timeline.count; ++scan) {
                struct TimelineEvent_Compat *live = &forged.world.timeline.events[scan];
                if (live->kind == TIMELINE_EVENT_PLAY_SOUND) {
                    if (variant == 0) live->aux0 = 34;
                    else live->aux4 = 255;
                }
            }
            for (scan = 0; scan < 3; ++scan) {
                int emission;
                (void)M11_GameView_AdvanceIdleTick(&forged);
                for (emission = 0; emission < forged.lastTickResult.emissionCount; ++emission)
                    if (forged.lastTickResult.emissions[emission].kind == EMIT_SOUND_REQUEST)
                        emitted++;
            }
            CHECK(emitted == 0, "atari_c20_forged_semantic_or_priority_does_not_emit");
            M11_GameView_Shutdown(&forged);
        }
        {
            struct GameWorld_Compat rejected_world;
            struct DM1_EventQueue_V1 rejected_queue;
            int rejected;
            test_write_be16(plain_events + (size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 8u, 22u);
            CHECK(test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events),
                  "atari_c20_invalid_native_index_reauthenticates_c3");
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                save, file_size, &rejected_world, &rejected_queue, NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u,
                  "atari_c20_invalid_native_index_rejects_transactionally");
        }
    }
    if (square_timer) {
        struct GameWorld_Compat rejected_world;
        struct DM1_EventQueue_V1 rejected_queue;
        int rejected;
        plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 9u] = 3u;
        CHECK(test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events),
              "atari_square_invalid_effect_reauthenticates_c3");
        memset(&rejected_world, 0xa5, sizeof(rejected_world));
        memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
        rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
            save, file_size, &rejected_world, &rejected_queue, NULL);
        CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                  ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                  ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
              "atari_square_invalid_effect_rejects_transactionally");
    }
    if (door_timer || event_type == DM1_EVENT_FAKEWALL || generator_timer) {
        struct GameWorld_Compat rejected_world;
        struct DM1_EventQueue_V1 rejected_queue;
        int rejected;
        plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 9u] = 0u;
        plain_events[(size_t)event_index * DM1_V1_ATARI_SAVE_EVENT_BYTES + 6u] = 255u;
        CHECK(test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events),
              "atari_door_invalid_location_reauthenticates_c3");
        memset(&rejected_world, 0xa5, sizeof(rejected_world));
        memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
        rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
            save, file_size, &rejected_world, &rejected_queue, NULL);
        CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                  ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                  ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
              "atari_door_invalid_location_rejects_transactionally");
    }
    if (light_timer) {
        struct GameWorld_Compat rejected_world;
        struct DM1_EventQueue_V1 rejected_queue;
        int rejected;
        test_write_be16(plain_events + (size_t)event_index *
            DM1_V1_ATARI_SAVE_EVENT_BYTES + 6u, 16u);
        CHECK(test_atari_rewrite_part(save, file_size, receipt, 3u, plain_events),
              "atari_c70_invalid_magnitude_reauthenticates_c3");
        memset(&rejected_world, 0xa5, sizeof(rejected_world));
        memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
        rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
            save, file_size, &rejected_world, &rejected_queue, NULL);
        CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                  ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                  ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
              "atari_c70_invalid_magnitude_rejects_transactionally");
    }
    if (event_type == DM1_EVENT_POISON_CHAMPION) {
        uint8_t *invalid_save = (uint8_t *)malloc(file_size);
        struct GameWorld_Compat rejected_world;
        struct DM1_EventQueue_V1 rejected_queue;
        CHECK(invalid_save != NULL,
              "atari_c75_mismatch_fixture_allocates_copy");
        if (invalid_save) {
            int rejected;
            memcpy(invalid_save, save, file_size);
            plain_party[(size_t)champion *
                DM1_V1_ATARI_SAVE_CHAMPION_BYTES + 42u] = 0u;
            CHECK(test_atari_rewrite_part(invalid_save, file_size, receipt,
                                          2u, plain_party),
                  "atari_c75_mismatch_fixture_reauthenticates_c2");
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid_save, file_size, &rejected_world, &rejected_queue,
                NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                      ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                  "atari_c75_count_mismatch_fails_transactionally");
            memcpy(invalid_save, save, file_size);
            plain_events[(size_t)event_index *
                DM1_V1_ATARI_SAVE_EVENT_BYTES + 7u] = 0u;
            CHECK(test_atari_rewrite_part(invalid_save, file_size, receipt,
                                          3u, plain_events),
                  "atari_c75_zero_attack_fixture_reauthenticates_c3");
            memset(&rejected_world, 0xa5, sizeof(rejected_world));
            memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
            rejected = dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                invalid_save, file_size, &rejected_world, &rejected_queue,
                NULL);
            CHECK(rejected == DM1_V1_ATARI_SAVE_ERR_COUNTS &&
                      ((const uint8_t *)&rejected_world)[0] == 0xa5u &&
                      ((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                  "atari_c75_zero_attack_fails_transactionally");
            free(invalid_save);
        }
    }
cleanup:
    free(save);
    free(plain_party);
    free(plain_events);
    free(plain_heap);
}

static void test_real_atari_v10_save_receipt(void) {
    const char *path = g_atari_v10_save_path;
    uint8_t *bytes;
    size_t file_size;
    Dm1V1AtariSaveF0435Receipt receipt;
    int rc;
    size_t i;

    if (!path || !path[0]) return;
    bytes = NULL;
    file_size = 0u;
    CHECK((strstr(path, "::")
               ? asset_read_virtual_path_alloc(path, &bytes, &file_size)
               : asset_read_path_alloc(path, &bytes, &file_size)) && bytes &&
              file_size > 0u,
          "real_atari_save_read_bounded_path");
    if (!bytes || file_size == 0u) { free(bytes); return; }

    memset(&receipt, 0, sizeof(receipt));
    rc = dm1_v1_original_save_atari_f0435_receipt_bytes(
        bytes, file_size, &receipt);
    if (g_atari_v10_expect_part_rejection) {
        CHECK(rc == DM1_V1_ATARI_SAVE_ERR_PART &&
              receipt.parts_authenticated == 2u &&
              receipt.actual_checksums[2] != receipt.expected_checksums[2],
              "real_atari_backup_corrupt_party_part_rejected");
        free(bytes);
        return;
    }
    CHECK(rc == DM1_V1_ATARI_SAVE_OK, "real_atari_save_full_receipt");
    CHECK(receipt.header_authenticated && receipt.body_authenticated &&
          receipt.dungeon_layout_authenticated &&
          receipt.parts_authenticated == DM1_V1_ATARI_SAVE_PART_COUNT,
          "real_atari_save_all_f0435_f0434_sections");
    CHECK(receipt.classify.format_id == 1u &&
          receipt.part_byte_counts[0] == 128u &&
          receipt.part_byte_counts[1] == 960u &&
          receipt.part_byte_counts[2] == 3328u &&
          receipt.part_byte_counts[3] == 4630u &&
          receipt.part_byte_counts[4] == 926u,
          "real_atari_save_source_part_lengths");
    for (i = 0u; i < DM1_V1_ATARI_SAVE_PART_COUNT; ++i) {
        CHECK(receipt.expected_checksums[i] == receipt.actual_checksums[i],
              "real_atari_save_part_checksum");
    }
    CHECK(receipt.party_champion_count > 0u &&
          receipt.party_champion_count <= 4u &&
          receipt.party_map_x >= 0 && receipt.party_map_x < 32 &&
          receipt.party_map_y >= 0 && receipt.party_map_y < 32 &&
          receipt.party_direction >= 0 && receipt.party_direction <= 3 &&
          receipt.party_map_index >= 0 &&
          receipt.party_map_index < receipt.dungeon_map_count &&
          (receipt.leader_index == -1 ||
           (receipt.leader_index >= 0 &&
            receipt.leader_index < (int16_t)receipt.party_champion_count)) &&
          (receipt.magic_caster_champion_index == -1 ||
           (receipt.magic_caster_champion_index >= 0 &&
            receipt.magic_caster_champion_index <
                (int16_t)receipt.party_champion_count)) &&
          receipt.event_count <= receipt.event_capacity &&
          receipt.first_unused_event_index <= receipt.event_capacity &&
          receipt.current_active_group_count <=
              receipt.maximum_active_group_count &&
          receipt.last_projectile_disabled_movement_direction <= 3u,
          "real_atari_save_global_state_bounds");
    if (g_atari_v10_expect_english_reference_pose) {
        /* This authentic sample has LeaderIndex 0. The bounded decoder also
         * admits ReDMCSB's CM1_CHAMPION_NONE (-1) source sentinel. */
        CHECK(receipt.party_champion_count == 4u &&
              receipt.game_time == 17999u &&
              receipt.last_random_number == UINT32_C(1579908910) &&
              receipt.party_map_x == 18 && receipt.party_map_y == 26 &&
              receipt.party_direction == 3 && receipt.party_map_index == 1 &&
              receipt.leader_index == 0 &&
              receipt.magic_caster_champion_index == 3 &&
              receipt.event_count == 5u &&
              receipt.first_unused_event_index == 5u &&
              receipt.event_capacity == 463u &&
              receipt.current_active_group_count == 4u &&
              receipt.maximum_active_group_count == 60u &&
              receipt.disabled_movement_ticks == 0 &&
              receipt.projectile_disabled_movement_ticks == 0 &&
              receipt.last_projectile_disabled_movement_direction == 1u,
              "real_atari_save_c0_fields_match_nested_en_sample");
    }
    CHECK(receipt.dungeon_offset == 10484u &&
          receipt.dungeon_byte_count == 37226u &&
          receipt.dungeon_map_count == 14u &&
          receipt.dungeon_ornament_seed == 99u &&
          receipt.dungeon_column_count == 412u,
          "real_atari_save_f0434_exact_tail_layout");

    {
        Dm1V1AtariSavePartyReceipt party;
        Dm1V1AtariSavePartyReceipt untouched;
        uint8_t *corrupt = (uint8_t *)malloc(file_size);
        unsigned int portrait_byte;
        int portrait_has_data = 0;
        int c2_rejected = 0;
        memset(&party, 0, sizeof(party));
        CHECK(dm1_v1_original_save_atari_f0435_party_receipt_bytes(
                  bytes, file_size, &party, NULL) == DM1_V1_ATARI_SAVE_OK,
              "real_atari_save_decodes_authenticated_c2_receipt");
        for (portrait_byte = 0u;
             portrait_byte < DM1_V1_ATARI_SAVE_PORTRAIT_BYTES;
             ++portrait_byte) {
            if (party.champions[0].planar_portrait[portrait_byte] != 0u) {
                portrait_has_data = 1;
                break;
            }
        }
        CHECK(party.champions[0].direction <= 3u &&
                  party.champions[0].cell <= 3u &&
                  party.champions[0].name[0] != 0u &&
                  party.champions[0].health_current <=
                      party.champions[0].health_maximum &&
                  portrait_has_data,
              "real_atari_save_c2_keeps_source_champion_fields");
        CHECK(corrupt != NULL, "real_atari_save_allocates_c2_corruption_copy");
        if (corrupt) {
            memcpy(corrupt, bytes, file_size);
            for (portrait_byte = 0u; portrait_byte < 64u; ++portrait_byte) {
                corrupt[receipt.part_offsets[2u] + portrait_byte] ^= 1u;
                memset(&untouched, 0xa5, sizeof(untouched));
                if (dm1_v1_original_save_atari_f0435_party_receipt_bytes(
                        corrupt, file_size, &untouched, NULL) ==
                    DM1_V1_ATARI_SAVE_ERR_PART) {
                    c2_rejected = 1;
                    break;
                }
            }
            CHECK(c2_rejected, "corrupt_authenticated_c2_is_rejected");
            CHECK(!c2_rejected ||
                      ((const uint8_t *)&untouched)[0] == 0xa5u,
                  "rejected_c2_does_not_publish_partial_receipt");
            free(corrupt);
        }
    }

    {
        struct DM1_EventQueue_V1 queue;
        unsigned int event;
        unsigned int active_events = 0u;
        memset(&queue, 0, sizeof(queue));
        CHECK(dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
                  bytes, file_size, &queue, NULL) == DM1_V1_ATARI_SAVE_OK,
              "real_atari_save_materializes_authenticated_c3_c4_queue");
        CHECK(queue.gameTick == receipt.game_time &&
                  queue.eventCount == receipt.event_count &&
                  queue.maxEvents == receipt.event_capacity &&
                  queue.firstUnusedIndex == receipt.first_unused_event_index,
              "real_atari_save_c3_c4_queue_matches_c0_counts");
        for (event = 0u; event < (unsigned int)queue.eventCount; ++event) {
            CHECK(queue.timeline[event] < queue.maxEvents &&
                      queue.events[queue.timeline[event]].type != DM1_EVENT_NONE,
                  "real_atari_save_c4_heap_owns_live_c3_event");
        }
        for (event = 0u; event < (unsigned int)queue.maxEvents; ++event) {
            if (queue.events[event].type != DM1_EVENT_NONE) ++active_events;
        }
        CHECK(active_events == (unsigned int)queue.eventCount,
              "real_atari_save_c4_heap_owns_every_active_c3_event");
        {
            Dm1V1AtariSavePartyReceipt source_party;
            memset(&source_party, 0, sizeof(source_party));
            CHECK(dm1_v1_original_save_atari_f0435_party_receipt_bytes(
                      bytes, file_size, &source_party, NULL) ==
                      DM1_V1_ATARI_SAVE_OK,
                  "atari_c11_fixture_reads_authenticated_c2");
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                                          &queue, &source_party,
                                          DM1_EVENT_ENABLE_CHAMPION_ACTION, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                                          &queue, &source_party,
                                          DM1_EVENT_POISON_CHAMPION, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_INVISIBILITY, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_THIEVES_EYE, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_FOOTPRINTS, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_CHAMPION_SHIELD, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_PARTY_SHIELD, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_SPELLSHIELD, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_FIRESHIELD, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_LIGHT, 2);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_LIGHT, -2);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_DOOR_ANIMATION, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_DOOR_DESTRUCTION, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_PIT, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_TELEPORTER, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_FAKEWALL, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_PLAY_SOUND, 4);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_PLAY_SOUND, 3);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_ENABLE_GROUP_GENERATOR, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_MOVE_GROUP_SILENT, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_MOVE_GROUP_AUDIBLE, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_REMOVE_FLUXCAGE, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_EXPLOSION, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_MOVE_PROJECTILE_IGNORE_IMPACTS, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_MOVE_PROJECTILE, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_MOVE_PROJECTILE, 1);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_VI_ALTAR_REBIRTH, 0);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_VI_ALTAR_REBIRTH, 2);
            test_atari_c11_resume_sidecar(bytes, file_size, &receipt,
                &queue, &source_party, DM1_EVENT_VI_ALTAR_REBIRTH, 3);
        }
        {
            uint8_t *corrupt = (uint8_t *)malloc(file_size);
            struct DM1_EventQueue_V1 rejected_queue;
            unsigned int byte;
            int c3_rejected = 0;
            CHECK(corrupt != NULL,
                  "real_atari_save_allocates_c3_corruption_copy");
            if (corrupt) {
                memcpy(corrupt, bytes, file_size);
                for (byte = 0u; byte < 64u; ++byte) {
                    corrupt[receipt.part_offsets[3u] + byte] ^= 1u;
                    memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
                    if (dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
                            corrupt, file_size, &rejected_queue, NULL) ==
                        DM1_V1_ATARI_SAVE_ERR_PART) {
                        c3_rejected = 1;
                        CHECK(((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                              "rejected_c3_does_not_publish_partial_event_queue");
                        break;
                    }
                }
                CHECK(c3_rejected,
                      "checksum_corrupt_c3_is_rejected_by_queue_materializer");
                free(corrupt);
            }
        }
        {
            uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
            uint8_t *orphan_save = (uint8_t *)malloc(file_size);
            uint8_t *plain_events = (uint8_t *)malloc(
                receipt.part_byte_counts[3u]);
            struct DM1_EventQueue_V1 rejected_queue;
            unsigned int orphan_index;
            int orphan_found = 0;
            CHECK(orphan_save != NULL && plain_events != NULL,
                  "real_atari_save_allocates_orphan_c3_fixture");
            if (orphan_save && plain_events) {
                uint16_t header_key;
                uint16_t event_key;
                memcpy(orphan_save, bytes, file_size);
                memcpy(header, bytes, sizeof(header));
                header_key = test_read_be16(header + 20u);
                (void)test_atari_f0419_decode(header + 256u, 256u,
                                               header_key);
                event_key = test_read_be16(header + 310u + 3u * 2u);
                memcpy(plain_events, bytes + receipt.part_offsets[3u],
                       receipt.part_byte_counts[3u]);
                (void)test_atari_f0419_decode(
                    plain_events, receipt.part_byte_counts[3u], event_key);
                for (orphan_index = 0u;
                     orphan_index < (unsigned int)queue.maxEvents;
                     ++orphan_index) {
                    if (queue.events[orphan_index].type == DM1_EVENT_NONE &&
                        orphan_index != queue.firstUnusedIndex) {
                        memcpy(plain_events +
                                   (size_t)orphan_index *
                                       DM1_V1_ATARI_SAVE_EVENT_BYTES,
                               plain_events,
                               DM1_V1_ATARI_SAVE_EVENT_BYTES);
                        orphan_found = 1;
                        break;
                    }
                }
                CHECK(orphan_found,
                      "real_atari_save_finds_unused_c3_event_for_orphan_probe");
                if (orphan_found && test_atari_rewrite_part(
                        orphan_save, file_size, &receipt, 3u,
                        plain_events)) {
                    memset(&rejected_queue, 0xa5, sizeof(rejected_queue));
                    CHECK(dm1_v1_original_save_atari_f0435_materialize_event_queue_bytes(
                              orphan_save, file_size, &rejected_queue, NULL) ==
                              DM1_V1_ATARI_SAVE_ERR_COUNTS,
                          "checksum_valid_active_c3_orphan_is_rejected");
                    CHECK(((const uint8_t *)&rejected_queue)[0] == 0xa5u,
                          "rejected_c3_orphan_does_not_publish_partial_queue");
                } else {
                    CHECK(0, "real_atari_save_rewrites_orphan_c3_checksum");
                    CHECK(0, "checksum_valid_active_c3_orphan_is_rejected");
                    CHECK(0, "rejected_c3_orphan_does_not_publish_partial_queue");
                }
            }
            free(plain_events);
            free(orphan_save);
        }
        {
            uint8_t *reaction_save = (uint8_t *)malloc(file_size);
            uint8_t *plain_events = (uint8_t *)malloc(
                receipt.part_byte_counts[3u]);
            struct GameWorld_Compat reaction_world;
            struct DM1_EventQueue_V1 reaction_queue;
            unsigned int source_event = (unsigned int)queue.maxEvents;
            unsigned int index;
            int mapped_c29 = 0;
            int source_group_creature_count = -1;
            int reaction_group_index = -1;
            int reaction_group_map_index = -1;
            int reaction_group_map_x = -1;
            int reaction_group_map_y = -1;
            CHECK(reaction_save != NULL && plain_events != NULL,
                  "real_atari_save_allocates_c29_reaction_fixture");
            if (reaction_save && plain_events) {
                uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
                uint16_t header_key;
                uint16_t event_key;
                memcpy(reaction_save, bytes, file_size);
                memcpy(header, bytes, sizeof(header));
                header_key = test_read_be16(header + 20u);
                (void)test_atari_f0419_decode(header + 256u, 256u,
                                               header_key);
                event_key = test_read_be16(header + 310u + 3u * 2u);
                memcpy(plain_events, bytes + receipt.part_offsets[3u],
                       receipt.part_byte_counts[3u]);
                (void)test_atari_f0419_decode(
                    plain_events, receipt.part_byte_counts[3u], event_key);
                for (index = 0u; index < (unsigned int)queue.eventCount;
                     ++index) {
                    const unsigned int candidate = queue.timeline[index];
                    if (queue.events[candidate].type ==
                            DM1_EVENT_UPDATE_ASPECT_GROUP ||
                        queue.events[candidate].type ==
                            DM1_EVENT_UPDATE_BEHAVIOR_GROUP) {
                        source_event = candidate;
                        break;
                    }
                }
                CHECK(source_event < (unsigned int)queue.maxEvents,
                      "real_atari_save_finds_group_event_for_c29_fixture");
                if (source_event < (unsigned int)queue.maxEvents) {
                    plain_events[(size_t)source_event *
                                     DM1_V1_ATARI_SAVE_EVENT_BYTES + 4u] =
                        DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE;
                }
                CHECK(source_event < (unsigned int)queue.maxEvents &&
                          test_atari_rewrite_part(
                              reaction_save, file_size, &receipt, 3u,
                              plain_events),
                      "real_atari_save_rewrites_group_event_as_c29");
                memset(&reaction_world, 0, sizeof(reaction_world));
                memset(&reaction_queue, 0, sizeof(reaction_queue));
                if (source_event < (unsigned int)queue.maxEvents &&
                    dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                        reaction_save, file_size, &reaction_world,
                        &reaction_queue, NULL) == DM1_V1_ATARI_SAVE_OK) {
                    for (index = 0u;
                         index < (unsigned int)reaction_world.timeline.count;
                         ++index) {
                        const struct TimelineEvent_Compat *live =
                            &reaction_world.timeline.events[index];
                        if (live->kind == TIMELINE_EVENT_CREATURE_REACTION &&
                            live->aux2 ==
                                DM1_EVENT_GROUP_REACTION_DANGER_ON_SQUARE &&
                            live->aux0 >= 0 && live->aux1 >= 0 &&
                            (live->aux4 &
                             TIMELINE_AUX4_SOURCE_PRIORITY_VALID)) {
                            mapped_c29 = 1;
                            source_group_creature_count = reaction_world.things->
                                groups[live->aux0].count;
                            break;
                        }
                    }
                }
                CHECK(mapped_c29,
                      "checksum_valid_atari_c29_maps_authenticated_group_reaction");
                for (index = 0u; index <
                     (unsigned int)reaction_world.creatureAICount; ++index) {
                    int owner = reaction_world.creatureAI[index].reserved0;
                    int map_index = -1;
                    int map_x = -1;
                    int map_y = -1;
                    if (owner >= 0 && owner < reaction_world.things->groupCount &&
                        reaction_world.things->groups[owner].count >
                            source_group_creature_count &&
                        test_atari_find_group_square(&reaction_world, owner,
                            &map_index, &map_x, &map_y)) {
                        source_group_creature_count =
                            reaction_world.things->groups[owner].count;
                        reaction_group_index = owner;
                        reaction_group_map_index = map_index;
                        reaction_group_map_x = map_x;
                        reaction_group_map_y = map_y;
                    }
                }
                if (mapped_c29) {
                    M11_GameViewState reaction_view;
                    unsigned int tick;
                    M11_GameView_Init(&reaction_view);
                    reaction_view.active = 1;
                    strcpy(reaction_view.sourceId, "dm1");
                    reaction_view.assetLoader.atariStDm1 = 1;
                    CHECK(M11_GameView_LoadDm1OriginalAtariSaveBytes(
                              &reaction_view, reaction_save, file_size,
                              "synthetic-authenticated-atari-c29") == 1,
                          "checksum_valid_atari_c29_adopts_in_m11");
                    if (reaction_view.world.ownsDungeon) {
                        for (tick = 0u; tick < 32u; ++tick) {
                            (void)M11_GameView_AdvanceIdleTick(&reaction_view);
                        }
                        CHECK(reaction_view.world.gameTick >=
                                  receipt.game_time + 32u &&
                                  reaction_view.world.creatureAICount == 4 &&
                                  !reaction_view.world.partyDead,
                              "atari_c29_reaction_dispatches_after_resume");
                    } else {
                        CHECK(0, "atari_c29_reaction_dispatches_after_resume");
                    }
                    M11_GameView_Shutdown(&reaction_view);
                } else {
                    CHECK(0, "checksum_valid_atari_c29_adopts_in_m11");
                    CHECK(0, "atari_c29_reaction_dispatches_after_resume");
                }
                F0883_WORLD_Free_Compat(&reaction_world);
                {
                    unsigned int raw_type;
                    for (raw_type = DM1_EVENT_GROUP_REACTION_HIT_BY_PROJECTILE;
                         raw_type <= DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3;
                         ++raw_type) {
                        uint8_t header[DM1_V1_ATARI_SAVE_F0435_HEADER_BYTES];
                        uint16_t header_key;
                        uint16_t event_key;
                        int mapped = 0;
                        int creature_ordinal = -1;
                        if (raw_type >= DM1_EVENT_UPDATE_ASPECT_CREATURE_0 &&
                            raw_type <= DM1_EVENT_UPDATE_ASPECT_CREATURE_3) {
                            creature_ordinal = (int)raw_type -
                                DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
                        } else if (raw_type >=
                                       DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0 &&
                                   raw_type <=
                                       DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_3) {
                            creature_ordinal = (int)raw_type -
                                DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0;
                        }
                        if (creature_ordinal > source_group_creature_count) {
                            continue;
                        }
                        memcpy(reaction_save, bytes, file_size);
                        memcpy(header, bytes, sizeof(header));
                        header_key = test_read_be16(header + 20u);
                        (void)test_atari_f0419_decode(header + 256u, 256u,
                                                       header_key);
                        event_key = test_read_be16(header + 310u + 3u * 2u);
                        memcpy(plain_events,
                               bytes + receipt.part_offsets[3u],
                               receipt.part_byte_counts[3u]);
                        (void)test_atari_f0419_decode(
                            plain_events, receipt.part_byte_counts[3u],
                            event_key);
                        plain_events[(size_t)source_event *
                                         DM1_V1_ATARI_SAVE_EVENT_BYTES] =
                            (uint8_t)reaction_group_map_index;
                        plain_events[(size_t)source_event *
                                         DM1_V1_ATARI_SAVE_EVENT_BYTES + 4u] =
                            (uint8_t)raw_type;
                        plain_events[(size_t)source_event *
                                         DM1_V1_ATARI_SAVE_EVENT_BYTES + 6u] =
                            (uint8_t)reaction_group_map_x;
                        plain_events[(size_t)source_event *
                                         DM1_V1_ATARI_SAVE_EVENT_BYTES + 7u] =
                            (uint8_t)reaction_group_map_y;
                        memset(&reaction_world, 0, sizeof(reaction_world));
                        memset(&reaction_queue, 0, sizeof(reaction_queue));
                        if (test_atari_rewrite_part(
                                reaction_save, file_size, &receipt, 3u,
                                plain_events) &&
                            dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                                reaction_save, file_size, &reaction_world,
                                &reaction_queue, NULL) ==
                                DM1_V1_ATARI_SAVE_OK) {
                            for (index = 0u;
                                 index < (unsigned int)reaction_world.timeline.count;
                                 ++index) {
                                if (reaction_world.timeline.events[index].kind ==
                                        TIMELINE_EVENT_CREATURE_REACTION &&
                                    reaction_world.timeline.events[index].aux2 ==
                                        (int)raw_type &&
                                    reaction_world.timeline.events[index].aux0 >= 0 &&
                                    (reaction_world.timeline.events[index].aux4 &
                                     TIMELINE_AUX4_SOURCE_PRIORITY_VALID)) {
                                    mapped = 1;
                                    break;
                                }
                            }
                        }
                        CHECK(mapped,
                              "checksum_valid_atari_reaction_type_maps_group_event");
                        if (mapped && (raw_type ==
                                DM1_EVENT_UPDATE_ASPECT_CREATURE_0 ||
                                raw_type ==
                                DM1_EVENT_UPDATE_BEHAVIOR_CREATURE_0)) {
                            M11_GameViewState reaction_view;
                            unsigned int tick;
                            const int isAspect = raw_type ==
                                DM1_EVENT_UPDATE_ASPECT_CREATURE_0;
                            M11_GameView_Init(&reaction_view);
                            reaction_view.active = 1;
                            strcpy(reaction_view.sourceId, "dm1");
                            reaction_view.assetLoader.atariStDm1 = 1;
                            CHECK(M11_GameView_LoadDm1OriginalAtariSaveBytes(
                                      &reaction_view, reaction_save, file_size,
                                      isAspect
                                          ? "synthetic-authenticated-atari-c33"
                                          : "synthetic-authenticated-atari-c38") == 1,
                                  isAspect
                                      ? "checksum_valid_atari_c33_adopts_in_m11"
                                      : "checksum_valid_atari_c38_adopts_in_m11");
                            for (tick = 0u; tick < 32u; ++tick) {
                                (void)M11_GameView_AdvanceIdleTick(&reaction_view);
                            }
                            CHECK(reaction_view.world.gameTick >=
                                      receipt.game_time + 32u &&
                                      reaction_view.world.creatureAICount == 4,
                                  isAspect
                                      ? "atari_c33_aspect_event_dispatches_after_resume"
                                      : "atari_c38_behavior_event_dispatches_after_resume");
                            M11_GameView_Shutdown(&reaction_view);
                        }
                        F0883_WORLD_Free_Compat(&reaction_world);
                    }
                }
            } else {
                CHECK(0, "real_atari_save_finds_group_event_for_c29_fixture");
                CHECK(0, "real_atari_save_rewrites_group_event_as_c29");
                CHECK(0,
                      "checksum_valid_atari_c29_maps_authenticated_group_reaction");
            }
            free(plain_events);
            free(reaction_save);
        }
    }

    {
        struct GameWorld_Compat session_world;
        struct DM1_EventQueue_V1 session_queue;
        unsigned int group_reactions = 0u;
        unsigned int watchdogs = 0u;
        int event;
        memset(&session_world, 0, sizeof(session_world));
        memset(&session_queue, 0, sizeof(session_queue));
        CHECK(dm1_v1_original_save_atari_f0435_materialize_session_bytes(
                  bytes, file_size, &session_world, &session_queue, NULL) ==
                  DM1_V1_ATARI_SAVE_OK,
              "real_atari_save_materializes_candidate_session_timeline");
        if (session_world.ownsDungeon) {
            for (event = 0; event < session_world.timeline.count; ++event) {
                const struct TimelineEvent_Compat *live =
                    &session_world.timeline.events[event];
                if (live->kind == TIMELINE_EVENT_CREATURE_REACTION) {
                    ++group_reactions;
                } else if (live->kind == TIMELINE_EVENT_WATCHDOG) {
                    ++watchdogs;
                }
            }
            CHECK(session_world.party.championCount == 4u &&
                      session_world.creatureAICount == 4 &&
                      session_world.timeline.nowTick == receipt.game_time &&
                      session_queue.gameTick == receipt.game_time &&
                      session_world.timeline.count == 5 &&
                      session_queue.eventCount == 5,
                  "real_atari_save_candidate_joins_c0_to_c4_owners");
            CHECK(group_reactions == 4u && watchdogs == 1u,
                  "real_atari_save_translates_c32_c37_and_c53_events");
            F0883_WORLD_Free_Compat(&session_world);
        } else {
            CHECK(0, "real_atari_save_candidate_joins_c0_to_c4_owners");
            CHECK(0, "real_atari_save_translates_c32_c37_and_c53_events");
        }
    }

    {
        M11_GameViewState atari_view;
        M11_GameView_Init(&atari_view);
        atari_view.active = 1;
        strcpy(atari_view.sourceId, "dm1");
        atari_view.assetLoader.atariStDm1 = 1;
        CHECK(M11_GameView_LoadDm1SavePath(&atari_view, path, NULL) == 1 &&
                  atari_view.world.gameTick == receipt.game_time &&
                  atari_view.world.timeline.nowTick == receipt.game_time &&
                  atari_view.world.party.mapIndex == receipt.party_map_index &&
                  atari_view.world.party.mapX == receipt.party_map_x &&
                  atari_view.world.party.mapY == receipt.party_map_y &&
                  atari_view.dm1ViewportRuntimeOrigin ==
                      DM1_V1_VIEWPORT_RUNTIME_ORIGIN_ORIGINAL_SAVE_ATARI &&
                  atari_view.dm1V1MovementPipeline.gameTick ==
                      receipt.game_time &&
                  atari_view.dm1SpellCasting.magicCasterIndex ==
                      receipt.magic_caster_champion_index,
              "real_atari_save_m11_load_path_adopts_playable_session");
        CHECK(M11_GameView_AdvanceIdleTick(&atari_view) !=
                  M11_GAME_INPUT_IGNORED &&
                  atari_view.world.gameTick > receipt.game_time,
              "real_atari_save_resumed_timeline_advances");
        {
            const int old_direction = atari_view.world.party.direction;
            CHECK(M11_GameView_HandleInput(
                      &atari_view, M12_MENU_INPUT_TURN_LEFT) ==
                      M11_GAME_INPUT_REDRAW &&
                  atari_view.world.party.direction ==
                      ((old_direction + 3) & 3),
                  "real_atari_save_accepts_first_turn_after_resume");
        }
        {
            unsigned int tick;
            for (tick = 0u; tick < 32u; ++tick) {
                (void)M11_GameView_AdvanceIdleTick(&atari_view);
            }
            CHECK(atari_view.world.gameTick >= receipt.game_time + 32u &&
                      atari_view.world.timeline.count == 0 &&
                      atari_view.world.timeline.nowTick <=
                          atari_view.world.gameTick,
                  "real_atari_save_runs_group_events_after_resume");
        }
        M11_GameView_Shutdown(&atari_view);
    }

    {
        struct GameWorld_Compat world;
        unsigned int group;
        memset(&world, 0, sizeof(world));
        CHECK(dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
                  bytes, file_size, &world, NULL) == DM1_V1_ATARI_SAVE_OK,
              "real_atari_save_materializes_f0434_before_c1");
        if (world.dungeon && world.things) {
            Dm1V1AtariSavePartyReceipt source_party;
            const uint8_t *source_tail = bytes + receipt.dungeon_offset;
            const size_t source_group_offset = test_amiga_tail_thing_offset(
                source_tail, receipt.dungeon_byte_count, THING_TYPE_GROUP);
            const unsigned int source_group_rows =
                test_read_be16(source_tail + 12u + THING_TYPE_GROUP * 2u);
            unsigned int source_group;
            int raw_group_rows_match = source_group_offset != 0u &&
                source_group_rows == (unsigned int)world.things->groupCount &&
                world.things->rawThingData[THING_TYPE_GROUP] != NULL;
            for (source_group = 0u; raw_group_rows_match &&
                 source_group < source_group_rows; ++source_group) {
                const uint8_t *source = source_tail + source_group_offset +
                    (size_t)source_group * 16u;
                const uint8_t *canonical =
                    world.things->rawThingData[THING_TYPE_GROUP] +
                    (size_t)source_group * 16u;
                const struct DungeonGroup_Compat *decoded =
                    &world.things->groups[source_group];
                unsigned int byte;
                for (byte = 0u; byte < 16u; ++byte) {
                    const unsigned int expected_byte =
                        byte == 4u || byte == 5u ? byte : (byte ^ 1u);
                    if (canonical[byte] != source[expected_byte]) {
                        raw_group_rows_match = 0;
                        break;
                    }
                }
                if (decoded->creatureType != source[4u] ||
                    decoded->cells != source[5u] ||
                    decoded->next != test_read_be16(source) ||
                    decoded->slot != test_read_be16(source + 2u) ||
                    decoded->health[0] != test_read_be16(source + 6u) ||
                    decoded->health[1] != test_read_be16(source + 8u) ||
                    decoded->health[2] != test_read_be16(source + 10u) ||
                    decoded->health[3] != test_read_be16(source + 12u) ||
                    decoded->behavior != (source[15u] & 0x0fu) ||
                    decoded->count != ((source[15u] >> 5u) & 0x03u) ||
                    decoded->direction != ((source[14u] >> 0u) & 0x03u)) {
                    raw_group_rows_match = 0;
                }
            }
            CHECK(raw_group_rows_match,
                  "real_atari_save_all_f0434_group_rows_match_big_endian_source");
            unsigned int skill;
            CHECK(dm1_v1_original_save_atari_f0435_party_receipt_bytes(
                      bytes, file_size, &source_party, NULL) ==
                      DM1_V1_ATARI_SAVE_OK,
                  "real_atari_save_reads_c2_before_runtime_materialization");
            CHECK(dm1_v1_original_save_atari_f0435_materialize_party_bytes(
                      bytes, file_size, &world, NULL) == DM1_V1_ATARI_SAVE_OK,
                  "real_atari_save_materializes_c0_c2_runtime_party");
            CHECK(world.party.championCount == receipt.party_champion_count &&
                      world.party.activeChampionIndex == receipt.leader_index &&
                      world.party.mapIndex == receipt.party_map_index &&
                      world.partyMapIndex == receipt.party_map_index &&
                      world.gameTick == receipt.game_time,
                  "real_atari_save_runtime_party_matches_c0_position");
            CHECK(world.party.champions[0].present &&
                      world.party.champions[0].portraitBitmapValid &&
                      world.party.champions[0].hp.current ==
                          source_party.champions[0].health_current &&
                      world.party.champions[0].mana.current ==
                          source_party.champions[0].mana_current &&
                      world.party.champions[0].mana.maximum ==
                          source_party.champions[0].mana_maximum &&
                      world.lifecycle.champions[0].maxMana ==
                          source_party.champions[0].mana_maximum &&
                      world.party.champions[0].poisonDose == 0u &&
                      world.lifecycle.champions[0].poisonEventCount ==
                          source_party.champions[0].poison_event_count &&
                      world.lifecycle.champions[0].shieldDefense ==
                          source_party.champions[0].shield_defense,
                  "real_atari_save_separates_poison_timers_from_dose");
            CHECK(world.disabledMovementTicks ==
                      receipt.disabled_movement_ticks &&
                      world.projectileDisabledMovementTicks ==
                      receipt.projectile_disabled_movement_ticks &&
                      world.lastProjectileDisabledMovementDirection ==
                      receipt.last_projectile_disabled_movement_direction,
                  "real_atari_save_materializes_c0_movement_cooldowns");
            CHECK(world.pc34PartyScentReceiptValid &&
                      world.pc34PartyScentReceipt.count ==
                          source_party.scent_count &&
                      world.pc34PartyScentReceipt.count == 24u &&
                      F0890d_ORCH_PublishPartyScentReceipt_Compat(
                          &world, &world.pc34PartyScentReceipt,
                          world.pc34PartyScentReceiptFingerprint),
                  "real_atari_save_materializes_and_validates_all_source_scents");
            for (skill = 0u; skill < 20u; ++skill) {
                CHECK(world.lifecycle.champions[0].skills20[skill].experience ==
                          source_party.champions[0].skills[skill].experience &&
                          world.lifecycle.champions[0].skills20[skill].temporaryExperience ==
                          source_party.champions[0].skills[skill].temporary_experience,
                      "real_atari_save_preserves_all_twenty_runtime_skills");
            }
            /* Keep this C1 component test independent of the C2 result while
             * still supplying the source party map required by F0196. */
            world.partyMapIndex = receipt.party_map_index;
            world.party.mapIndex = receipt.party_map_index;
            CHECK(dm1_v1_original_save_atari_f0435_materialize_active_groups_bytes(
                      bytes, file_size, &world, NULL) == DM1_V1_ATARI_SAVE_OK,
                  "real_atari_save_materializes_authenticated_c1_groups");
            CHECK(world.creatureAICount == receipt.current_active_group_count &&
                      world.creatureAICount == 4,
                  "real_atari_save_c1_compacts_four_live_groups");
            for (group = 0u; group < (unsigned int)world.creatureAICount; ++group) {
                const int group_index = world.creatureAI[group].reserved0;
                CHECK(group_index >= 0 && group_index < world.things->groupCount &&
                          world.things->groups[group_index].next != THING_NONE &&
                          world.things->groups[group_index].cells == group,
                      "real_atari_save_c1_uses_loaded_group_owner_and_compact_index");
            }
        } else {
            CHECK(0, "real_atari_save_dungeon_world_available_for_c1");
        }
        F0883_WORLD_Free_Compat(&world);
    }
    {
        struct GameWorld_Compat world;
        uint8_t *corrupt = (uint8_t *)malloc(file_size);
        memset(&world, 0, sizeof(world));
        CHECK(corrupt != NULL, "real_atari_save_allocates_c1_corruption_copy");
        if (corrupt) {
            memcpy(corrupt, bytes, file_size);
            corrupt[receipt.part_offsets[1u] + 4u] ^= 1u;
            CHECK(dm1_v1_original_save_atari_f0435_materialize_dungeon_bytes(
                      bytes, file_size, &world, NULL) == DM1_V1_ATARI_SAVE_OK,
                  "real_atari_save_loads_dungeon_before_corrupt_c1_probe");
            if (world.dungeon && world.things) {
                world.partyMapIndex = receipt.party_map_index;
                world.party.mapIndex = receipt.party_map_index;
                CHECK(dm1_v1_original_save_atari_f0435_materialize_active_groups_bytes(
                          corrupt, file_size, &world, NULL) ==
                          DM1_V1_ATARI_SAVE_ERR_PART,
                      "corrupt_authenticated_c1_is_rejected");
                CHECK(world.creatureAICount == 0,
                      "rejected_c1_does_not_publish_partial_active_groups");
            } else {
                CHECK(0, "real_atari_save_dungeon_world_available_for_c1_rejection");
            }
            free(corrupt);
        }
        F0883_WORLD_Free_Compat(&world);
    }

    /* A bit flip in an original save part or a different-campaign dungeon
     * header must not survive its corresponding receipt gate. */
    if (file_size > (size_t)receipt.part_offsets[3] + 20u) {
        uint8_t saved = bytes[receipt.part_offsets[3] + 20u];
        bytes[receipt.part_offsets[3] + 20u] ^= 1u;
        CHECK(dm1_v1_original_save_atari_f0435_receipt_bytes(
                  bytes, file_size, &receipt) ==
                  DM1_V1_ATARI_SAVE_ERR_PART,
              "real_atari_save_corrupt_part_rejected");
        bytes[receipt.part_offsets[3] + 20u] = saved;
    }
    bytes[10484u + 1u] ^= 1u;
    CHECK(dm1_v1_original_save_atari_f0435_receipt_bytes(
              bytes, file_size, &receipt) ==
              DM1_V1_ATARI_SAVE_ERR_DUNGEON,
          "real_atari_save_wrong_campaign_tail_rejected");
    free(bytes);
}

int main(int argc, char **argv) {
    test_rebirth_bones_policy_catalog();
    int arg;
    g_atari_v10_save_path = argc > 1 ? argv[1]
                                     : getenv("FIRESTAFF_DM1_ATARI_V10_SAVE");
    for (arg = 2; arg < argc; ++arg) {
        if (strcmp(argv[arg], "--expect-part-rejection") == 0) {
            g_atari_v10_expect_part_rejection = 1;
        } else if (strcmp(argv[arg], "--expect-atari-en-save") == 0) {
            g_atari_v10_expect_english_reference_pose = 1;
        }
    }
    test_null_rejection();
    test_small_rejection();
    test_wrong_count();
    test_pc34_format_rejection();
    test_zeroed_header_rejection();
    test_receipt_null();
    test_atari_planar_portrait_to_runtime();
    test_compressed_rejection();
    test_a36_raw_extended_sound_index();
    test_a36_audio_busy_pair_reuse();
    test_real_amiga_v20_graphics_receipt();
    test_real_amiga_v20_save_disk_receipt();
    test_real_atari_v10_save_receipt();
    printf("dm1_v1_amiga_graphics_dat: %d passed, %d failed\n", g_pass, g_fail);
    return g_fail ? 1 : 0;
}
