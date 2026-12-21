#include "nexus_v1_engine.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures;

#define NEXUS_SAL_EXB_SHARED_PREFIX_BYTES 0x45bb5u
#define NEXUS_DM_BIN_IMAGE_BASE 0x06010000u
#define NEXUS_DM_BIN_SNDLEV_POINTER_TABLE_OFFSET 0x3bd94u
#define NEXUS_DM_BIN_SNDLEV_FIRST_STRING_ADDRESS 0x06048f34u

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        printf("FAIL: %s\n", msg); \
        ++g_failures; \
    } \
} while (0)

typedef struct {
    int play_calls, stop_calls, play_result;
} TestCdTransport;

static int test_cd_play(const char *path, void *userdata)
{
    TestCdTransport *transport = userdata;
    (void)path;
    ++transport->play_calls;
    return transport->play_result;
}

static void test_cd_stop(void *userdata)
{
    ++((TestCdTransport *)userdata)->stop_calls;
}

static void test_music_mute_stops_transport(void)
{
    Nexus_SoundEngine eng;
    TestCdTransport transport = {0};
    nexus_sound_init(&eng);
    nexus_sound_set_cd_callbacks(&eng, test_cd_play, test_cd_stop, &transport);
    eng.cd_playing = 1;
    nexus_sound_set_music(&eng, 0);
    CHECK(!eng.music_enabled && !eng.cd_playing && !eng.cd_paused &&
          transport.stop_calls == 1, "muting stops an active CD transport");
    nexus_sound_set_music(&eng, 0);
    CHECK(transport.stop_calls == 1, "repeated mute does not stop twice");
    eng.cd_paused = 1;
    strcpy(eng.cd_track_path, "transport-test");
    CHECK(nexus_sound_cd_resume(&eng) == 0 && !transport.play_calls && eng.cd_paused,
          "muted music cannot resume");
    nexus_sound_set_music(&eng, 1);
    transport.play_result = -1;
    CHECK(nexus_sound_cd_resume(&eng) == -1 && eng.cd_paused && !eng.cd_playing,
          "failed transport resume preserves paused state");
    transport.play_result = 0;
    CHECK(nexus_sound_cd_resume(&eng) == 0 && !eng.cd_paused && eng.cd_playing,
          "successful transport resume restores playing state");
    CHECK(nexus_sound_cd_pause(&eng) == 0 && eng.cd_paused && !eng.cd_playing &&
          transport.stop_calls == 2, "pause stops the active transport");
    CHECK(nexus_sound_cd_pause(&eng) == 0 && transport.stop_calls == 2,
          "repeated pause does not stop twice");
    transport.play_result = -1;
    CHECK(nexus_sound_cd_resume(&eng) == -1 && eng.cd_paused && !eng.cd_playing,
          "resume failure after pause preserves transport state");
    transport.play_result = 0;
    CHECK(nexus_sound_cd_resume(&eng) == 0 && !eng.cd_paused && eng.cd_playing,
          "resume after pause restores transport state");
    nexus_sound_set_music(&eng, 0);
    CHECK(!eng.cd_paused && !eng.cd_playing && transport.stop_calls == 3,
          "mute after resume stops the transport");
    nexus_sound_set_music(&eng, 1);
    eng.cd_paused = 1;
    CHECK(nexus_sound_cd_resume(&eng) == 0 && eng.cd_playing &&
          nexus_sound_cd_pause(&eng) == 0 && eng.cd_paused,
          "transport pauses before fade");
    nexus_sound_music_fade(&eng, 100);
    {
        int calls = transport.play_calls;
        CHECK(!eng.cd_paused && !eng.cd_playing &&
              nexus_sound_cd_resume(&eng) == 0 && transport.play_calls == calls,
              "fade retires the paused transport");
    }
    nexus_sound_shutdown(&eng);
}

static unsigned int read_u32_be(const unsigned char *p) {
    return ((unsigned int)p[0] << 24) |
           ((unsigned int)p[1] << 16) |
           ((unsigned int)p[2] << 8) |
           (unsigned int)p[3];
}

static void test_missing_assets_block_playback(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng, 0, NULL, 0, NULL, 0) == 0,
          "empty level sound load succeeds for receipt");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "empty sound runtime receipt emits");
    CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_MISSING_ASSET,
          "missing SAL/MAP blocks runtime SFX");
    CHECK(receipt.blocks_real_sfx_playback == 1 &&
          receipt.fallback_visuals_permitted == 0,
          "missing SFX route forbids fallback playback");
    CHECK(strcmp(nexus_sound_sfx_runtime_status_name(receipt.status),
                 "blocked-missing-asset") == 0,
          "missing SFX status name is stable");
    nexus_sound_shutdown(&eng);
}

static void test_level_cd_selector_stays_unbound(void) {
    CHECK(nexus_v1_cd_track_for_level(0) == -1 &&
          nexus_v1_cd_track_for_level(15) == -1 &&
          nexus_v1_audio_cd_track_for_level_receipt(0) == -1,
          "retail CDDA layout does not invent a level-to-track selector");
}

static void test_audio_decode_capability_stays_fail_closed(void) {
    CHECK(nexus_v1_audio_decode_supported(NEXUS_V1_AUDIO_KIND_MAP_TABLE) == 1 &&
          nexus_v1_audio_decode_supported(NEXUS_V1_AUDIO_KIND_SAL_BANK) == 0 &&
          nexus_v1_audio_decode_supported(NEXUS_V1_AUDIO_KIND_SOUND_DRIVER) == 0,
          "only bounded MAP inspection is advertised; SAL/SDDRVS decoding stays closed");
}

static void test_event_dispatch_stays_capture_gated_at_init(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0 &&
          nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.event_dispatch_source_verified == 0 &&
          receipt.blocks_real_sfx_playback == 1,
          "sound init does not manufacture an authenticated Saturn event dispatcher");
    nexus_sound_shutdown(&eng);
}

static void test_cd_selection_is_not_playback_readiness(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0,
          "sound engine initializes for CD selection audit");
    nexus_sound_set_data_root(&eng, "/tmp/firestaff-nexus-no-cd");
    CHECK(nexus_sound_cd_track(&eng, 2) == 0 &&
              eng.current_cd_track == 2 &&
              eng.cd_playing == 0 &&
              eng.cd_track_path[0] == '\0',
          "manual CD selection records provenance without claiming playback");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
              receipt.cd_track == -1 &&
              receipt.blocks_real_sfx_playback == 1,
          "CD selection does not manufacture a level binding or ready receipt");
    nexus_sound_shutdown(&eng);
}

static void test_size_matched_assets_block_decode(void) {
    Nexus_SoundEngine eng;
    Nexus_V1_AudioReceipt sal_expected;
    Nexus_V1_AudioReceipt map_expected;
    Nexus_SfxRuntimeReceipt receipt;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_v1_audio_expected_asset(NEXUS_V1_AUDIO_KIND_SAL_BANK,
                                        0,
                                        &sal_expected) == 0,
          "level 0 SAL expected row exists");
    CHECK(nexus_v1_audio_expected_asset(NEXUS_V1_AUDIO_KIND_MAP_TABLE,
                                        0,
                                        &map_expected) == 0,
          "level 0 MAP expected row exists");
    CHECK(sal_expected.expected_size == sizeof(sal_data) &&
          map_expected.expected_size == sizeof(map_data),
          "fixture sizes match level 0 audio receipts");
    memset(map_data, 0, sizeof(map_data));
    map_data[NEXUS_SFX_DOOR_OPEN] = 7;
    map_data[NEXUS_SFX_MENU_CONFIRM] = 11;
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng,
                                 0,
                                 sal_data,
                                 (int)sizeof(sal_data),
                                 map_data,
                                 (int)sizeof(map_data)) == 0,
          "size-matched SAL/MAP load succeeds");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "size-matched sound runtime receipt emits");
    CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE,
          "size-matched SAL blocks on unsupported sample decode");
    CHECK(receipt.sal_receipt.receipt_class ==
              NEXUS_V1_AUDIO_RECEIPT_SIZE_MATCH &&
          receipt.map_receipt.receipt_class ==
              NEXUS_V1_AUDIO_RECEIPT_SIZE_MATCH,
          "runtime receipt preserves SAL/MAP size-match classes");
    CHECK(receipt.sound_driver_receipt.kind ==
              NEXUS_V1_AUDIO_KIND_SOUND_DRIVER &&
          receipt.sound_driver_receipt.level_index == -1 &&
          receipt.sound_driver_receipt.expected_size == 26610u &&
          strcmp(receipt.sound_driver_receipt.expected_name, "SDDRVS.TSK") == 0,
          "runtime receipt keeps the source-locked SDDRVS identity separate from SAL/MAP");
    CHECK(receipt.cd_track == -1 &&
          receipt.level_index == 0 &&
          receipt.playback_enabled == 0,
          "runtime receipt exposes level 0 CD track without enabling playback");
    CHECK(receipt.sal_decode_supported == 0 &&
          receipt.sal_canonical_source_verified == 0 &&
          receipt.map_canonical_source_verified == 0 &&
          receipt.map_decode_supported == 1 &&
          receipt.map_event_count == 0 &&
          receipt.map_mapped_event_count == 0 &&
          receipt.map_first_sample_index == -1 &&
          receipt.map_last_sample_index == -1,
          "runtime receipt refuses raw MAP byte-to-event promotion");
    CHECK(receipt.sal_package_profile_supported == 0 &&
          receipt.sal_word_count == 0 &&
          receipt.sal_nonzero_byte_count == 0,
          "zero SAL package is profiled but not promoted");
    CHECK(receipt.blocks_real_sfx_playback == 1 &&
          receipt.fallback_visuals_permitted == 0,
          "unsupported decode forbids fallback playback");
    nexus_sound_play(&eng, NEXUS_SFX_MENU_CONFIRM);
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.last_event == NEXUS_SFX_MENU_CONFIRM &&
          receipt.last_sample_index == -1 &&
          receipt.last_event_record_found == 0,
          "blocked playback does not promote a raw MAP event route");
    CHECK(strcmp(nexus_sound_sfx_runtime_status_name(receipt.status),
                 "blocked-unsupported-decode") == 0,
          "unsupported decode status name is stable");
    nexus_sound_shutdown(&eng);
}

static void test_canonical_source_handoff_stays_decode_blocked(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    sal_data[0] = 1;
    CHECK(nexus_sound_init(&eng) == 0, "canonical handoff engine initializes");
    CHECK(nexus_sound_load_canonical_level(&eng, 0, sal_data,
                                           (int)sizeof(sal_data), map_data,
                                           (int)sizeof(map_data), 1, 1) == 0,
          "canonical source handoff loads");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.sal_canonical_source_verified == 1 &&
          receipt.map_canonical_source_verified == 1 &&
          receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
          receipt.blocks_real_sfx_playback == 1 &&
          receipt.playback_enabled == 0,
          "verified source does not promote unproven SAL playback");
    CHECK(receipt.sound_driver_canonical_source_verified == 0,
          "canonical SAL/MAP do not fabricate a Saturn sound-driver source");
    nexus_sound_set_driver_canonical_source_verified(&eng, 1);
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.sound_driver_canonical_source_verified == 1 &&
          receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
          receipt.blocks_real_sfx_playback == 1,
          "verified driver identity still cannot promote an unproven decoder");
    nexus_sound_shutdown(&eng);
}

static void test_sal_package_profile_blocks_playback(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(sal_data, 0, sizeof(sal_data));
    memset(map_data, 0, sizeof(map_data));
    sal_data[0] = 0x12;
    sal_data[1] = 0x34;
    sal_data[10] = 0x80;
    sal_data[11] = 0x01;
    sal_data[sizeof(sal_data) - 2] = 0x56;
    sal_data[sizeof(sal_data) - 1] = 0x78;
    map_data[NEXUS_SFX_FOOTSTEP] = 3;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng,
                                 0,
                                 sal_data,
                                 (int)sizeof(sal_data),
                                 map_data,
                                 (int)sizeof(map_data)) == 0,
          "profiled SAL/MAP load succeeds");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "profiled SAL runtime receipt emits");
    CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
          receipt.blocks_real_sfx_playback == 1 &&
          receipt.playback_enabled == 0,
          "profiled SAL still blocks unsafe playback");
    CHECK(receipt.sal_package_profile_supported == 1 &&
          receipt.sal_word_count == (int)(sizeof(sal_data) / 2) &&
          receipt.sal_nonzero_byte_count == 6 &&
          receipt.sal_high_bit_byte_count == 1 &&
          receipt.sal_zero_run_count == 2 &&
          receipt.sal_max_zero_run == (int)sizeof(sal_data) - 14 &&
          receipt.sal_first_nonzero_offset == 0 &&
          receipt.sal_last_nonzero_offset == (int)sizeof(sal_data) - 1 &&
          receipt.sal_checksum16 == ((0x1234 + 0x8001 + 0x5678) & 0xffff),
          "SAL package receipt records bounded byte/word metadata");
    nexus_sound_shutdown(&eng);
}

static void test_sal_container_preamble_stays_opaque(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(sal_data, 0, sizeof(sal_data));
    memset(map_data, 0, sizeof(map_data));
    memcpy(sal_data, "dsp01.EXB", 8);

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng, 0, sal_data, (int)sizeof(sal_data),
                                 map_data, (int)sizeof(map_data)) == 0,
          "known SAL preamble loads for bounded inspection");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "known SAL preamble receipt emits");
    CHECK(receipt.sal_container_preamble_supported == 1 &&
          receipt.sal_payload_offset == 8 &&
          receipt.sal_opaque_payload_size == (int)sizeof(sal_data) - 8 &&
          receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
          receipt.blocks_real_sfx_playback == 1,
          "known preamble exposes only an opaque payload boundary");
    nexus_sound_shutdown(&eng);

    memset(sal_data, 0, sizeof(sal_data));
    memcpy(sal_data, "dsp02.EXB", 8);
    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine reinitializes");
    CHECK(nexus_sound_load_level(&eng, 0, sal_data, (int)sizeof(sal_data),
                                 map_data, (int)sizeof(map_data)) == 0,
          "unknown SAL preamble loads only for rejection");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "unknown SAL preamble receipt emits");
    CHECK(receipt.sal_container_preamble_supported == 0,
          "unknown preamble is not accepted");
    CHECK(receipt.sal_payload_offset == -1 &&
          receipt.sal_opaque_payload_size == 0,
          "unknown preamble has no payload boundary");
    CHECK(receipt.blocks_real_sfx_playback == 1 &&
          receipt.playback_enabled == 0,
          "unknown preamble cannot enable playback");
    nexus_sound_shutdown(&eng);
}

static void test_sfx_map_record_table_receipt(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(sal_data, 0, sizeof(sal_data));
    memset(map_data, 0, sizeof(map_data));
    sal_data[0x1000] = 0x10;
    sal_data[0x1001] = 0x20;
    sal_data[0x101f] = 0x80;
    sal_data[0x1400] = 0x30;
    sal_data[0x1401] = 0x40;
    sal_data[0x142f] = 0x90;
    map_data[0] = 0x53;
    map_data[1] = 0x46;
    map_data[23] = 0x80;
    map_data[24] = 0x10;
    map_data[25] = 0x04;
    map_data[26] = 0x00;
    map_data[27] = 0x20;
    map_data[28] = 0x00;
    map_data[29] = 0x00;
    map_data[30] = 0x10;
    map_data[31] = 0x00;
    map_data[32] = 0x11;
    map_data[33] = 0x05;
    map_data[34] = 0x00;
    map_data[35] = 0x30;
    map_data[36] = 0x00;
    map_data[37] = 0x00;
    map_data[38] = 0x14;
    map_data[39] = 0x00;
    map_data[40] = 0xff;
    map_data[41] = 0xff;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng,
                                 0,
                                 sal_data,
                                 (int)sizeof(sal_data),
                                 map_data,
                                 (int)sizeof(map_data)) == 0,
          "SFX MAP record fixture loads");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "SFX MAP record receipt emits");
    CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
          receipt.blocks_real_sfx_playback == 1,
          "SFX MAP record receipt still blocks playback");
    CHECK(receipt.map_header_checksum16 == (0x53 + 0x46 + 0x80) &&
          receipt.map_header_nonzero_byte_count == 3 &&
          receipt.map_header_distinct_byte_count == 4 &&
          receipt.map_header_transition_count == 3,
          "SFX MAP header receipt exposes bounded byte diagnostics");
    CHECK(receipt.map_record_table_supported == 1 &&
          receipt.map_record_count == 2 &&
          receipt.map_record_terminator_offset == 40 &&
          receipt.map_first_record_event == 0x10 &&
          receipt.map_min_record_event == 0x10 &&
          receipt.map_max_record_event == 0x11 &&
          receipt.map_record_event_span == 2 &&
          receipt.map_unique_record_event_count == 2 &&
          receipt.map_duplicate_record_event_count == 0 &&
          receipt.map_has_duplicate_record_events == 0 &&
          receipt.map_first_record_sal_offset == 0x1000 &&
          receipt.map_first_record_size == 0x20 &&
          receipt.map_last_record_sal_offset == 0x1400 &&
          receipt.map_max_record_end == 0x1430 &&
          receipt.map_total_record_bytes == 0x50 &&
          receipt.map_out_of_bounds_record_count == 0,
          "SFX MAP record table exposes bounded SAL windows");
    CHECK(receipt.map_first_window_checksum16 == 0xb0 &&
          receipt.map_first_window_nonzero_byte_count == 3 &&
          receipt.map_first_window_high_bit_byte_count == 1 &&
          receipt.map_last_window_checksum16 == 0x100 &&
          receipt.map_last_window_nonzero_byte_count == 3 &&
          receipt.map_last_window_high_bit_byte_count == 1,
          "SFX MAP record receipt profiles first and last SAL windows");
    CHECK(receipt.map_first_window_first_nonzero_relative_offset == 0 &&
          receipt.map_first_window_last_nonzero_relative_offset == 0x1f &&
          receipt.map_first_window_distinct_byte_count == 4 &&
          receipt.map_first_window_transition_count == 3 &&
          receipt.map_last_window_first_nonzero_relative_offset == 0 &&
          receipt.map_last_window_last_nonzero_relative_offset == 0x2f &&
          receipt.map_last_window_distinct_byte_count == 4 &&
          receipt.map_last_window_transition_count == 3,
          "SFX MAP record receipt exposes bounded payload diagnostics");
    nexus_sound_play(&eng, NEXUS_SFX_PIT_FALL);
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.last_event == NEXUS_SFX_PIT_FALL &&
          receipt.last_sample_index == -1 &&
          receipt.last_event_record_found == 0 &&
          receipt.last_event_sal_offset == -1 &&
          receipt.last_event_sal_size == 0,
          "blocked SFX event does not infer a MAP record identity");
    nexus_sound_play(&eng, NEXUS_SFX_MENU_CANCEL);
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.last_event == NEXUS_SFX_MENU_CANCEL &&
          receipt.last_event_record_found == 0 &&
          receipt.last_event_sal_offset == -1 &&
          receipt.last_event_sal_size == 0,
          "unmapped blocked SFX event keeps SAL window receipt empty");
    nexus_sound_shutdown(&eng);
}

static void test_sfx_map_duplicate_event_receipt(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    Nexus_SoundMapWindow window;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(sal_data, 0, sizeof(sal_data));
    memset(map_data, 0, sizeof(map_data));
    sal_data[0x1000] = 0x11;
    sal_data[0x1020] = 0x22;
    map_data[24] = 0x10;
    map_data[26] = 0x00;
    map_data[27] = 0x10;
    map_data[30] = 0x10;
    map_data[31] = 0x00;
    map_data[32] = 0x10;
    map_data[34] = 0x00;
    map_data[35] = 0x10;
    map_data[38] = 0x10;
    map_data[39] = 0x20;
    map_data[40] = 0x13;
    map_data[42] = 0x00;
    map_data[43] = 0x08;
    map_data[46] = 0x10;
    map_data[47] = 0x40;
    map_data[48] = 0xff;
    map_data[49] = 0xff;

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng,
                                 0,
                                 sal_data,
                                 (int)sizeof(sal_data),
                                 map_data,
                                 (int)sizeof(map_data)) == 0,
          "duplicate-event SFX MAP fixture loads");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.map_record_table_supported == 1 &&
          receipt.map_record_count == 3 &&
          receipt.map_min_record_event == 0x10 &&
          receipt.map_max_record_event == 0x13 &&
          receipt.map_record_event_span == 4 &&
          receipt.map_unique_record_event_count == 2 &&
          receipt.map_duplicate_record_event_count == 1 &&
          receipt.map_has_duplicate_record_events == 1,
          "SFX MAP record receipt exposes event range and duplicates");
    CHECK(nexus_sound_map_lookup_raw_selector(&eng, 0x10, &window) == -1,
          "ambiguous duplicate MAP selector cannot choose a SAL window");
    nexus_sound_play(&eng, NEXUS_SFX_PIT_FALL);
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
          receipt.last_event_record_found == 0 &&
          receipt.last_event_sal_offset == -1 &&
          receipt.last_event_sal_size == 0,
          "duplicate MAP records never select a host SFX route");
    nexus_sound_shutdown(&eng);
}

static void test_engine_raw_map_window_handoff_stays_opaque(void) {
    Nexus_V1_Engine engine;
    Nexus_V1_LevelSoundRouteReceipt route;
    static unsigned char sal_data[297082];
    static unsigned char map_data[66];

    memset(&engine, 0, sizeof(engine));
    memset(sal_data, 0, sizeof(sal_data));
    memset(map_data, 0, sizeof(map_data));
    sal_data[0x1000] = 0x12;
    sal_data[0x101f] = 0x80;
    map_data[24] = 0x42;
    map_data[25] = 0x7e;
    map_data[26] = 0x00;
    map_data[27] = 0x20;
    map_data[30] = 0x10;
    map_data[31] = 0x00;
    map_data[32] = 0xff;
    map_data[33] = 0xff;

    engine.level_loaded = 1;
    engine.level_aux_runtime_receipt.level_index = 0;
    engine.level_aux_runtime_receipt.sal.canonical_hash_verified = 1;
    engine.level_aux_runtime_receipt.map.canonical_hash_verified = 1;
    engine.level_aux_runtime_receipt.sound_driver.canonical_hash_verified = 1;
    CHECK(nexus_sound_init(&engine.audio) == 0,
          "engine-owned sound route initializes");
    CHECK(nexus_sound_load_canonical_level(&engine.audio, 0, sal_data,
                                           (int)sizeof(sal_data), map_data,
                                           (int)sizeof(map_data), 1, 1) == 0,
          "engine-owned raw MAP route loads canonical pair");
    memset(&route, 0, sizeof(route));
    CHECK(nexus_v1_current_level_sound_route_receipt(&engine, 0x42, &route) == 1 &&
          route.status == NEXUS_V1_LEVEL_SOUND_ROUTE_BOUND_OPAQUE &&
          route.level_index == 0 && route.raw_map_selector == 0x42 &&
          route.map_attribute == 0x7e && route.sal_offset == 0x1000 &&
          route.sal_size == 0x20 && route.canonical_sal_source_verified &&
          route.canonical_map_source_verified &&
          route.canonical_sound_driver_source_verified &&
          route.map_window_unique_and_bounded &&
          !route.saturn_event_dispatch_proven && !route.sal_decode_proven &&
          !route.playback_permitted && route.blocks_real_sfx_playback &&
          !route.fallback_visuals_permitted,
          "engine exposes only a verified opaque SNDLEV selector-to-SAL window");
    CHECK(nexus_v1_current_level_sound_route_receipt(&engine, 0x43, &route) == 0 &&
          route.status == NEXUS_V1_LEVEL_SOUND_ROUTE_BLOCKED_SELECTOR &&
          route.sal_offset == -1 && route.blocks_real_sfx_playback,
          "missing raw selector cannot produce a fallback route");
    engine.level_aux_runtime_receipt.map.canonical_hash_verified = 0;
    CHECK(nexus_v1_current_level_sound_route_receipt(&engine, 0x42, &route) == 0 &&
          route.status == NEXUS_V1_LEVEL_SOUND_ROUTE_BLOCKED_SOURCE &&
          route.sal_offset == -1 && route.blocks_real_sfx_playback,
          "unverified MAP source cannot reach the engine route");
    nexus_sound_shutdown(&engine.audio);
}

/* Compare the diagnostic PCM materialization with every byte-backed retail
 * descriptor. This does not establish SCSP timing or playback semantics. */
static int check_retail_pcm_samples(const Nexus_SoundEngine *eng,
                                    const unsigned char *data, size_t size)
{
    size_t base;
    int tone;
    if (!eng || !data || eng->sal_tone_bank_offset < 0 ||
        eng->sal_tone_bank_bytes <= 0) return 0;
    base = (size_t)eng->sal_tone_bank_offset;
    if (base > size || (size_t)eng->sal_tone_bank_bytes > size - base) return 0;
    for (tone = 4; tone < eng->sal_tone_entry_count; ++tone) {
        size_t descriptor, start, count, width, j;
        const unsigned char *entry;
        if ((size_t)(tone * 2 + 2) > (size_t)eng->sal_tone_bank_bytes) return 0;
        descriptor = ((size_t)data[base + tone * 2] << 8) | data[base + tone * 2 + 1];
        if (descriptor > (size_t)eng->sal_tone_bank_bytes ||
            14U > (size_t)eng->sal_tone_bank_bytes - descriptor) return 0;
        entry = data + base + descriptor;
        if ((entry[6] & 1U) || (entry[7] & 0x80U)) continue;
        width = (entry[7] & 0x10U) ? 1U : 2U;
        start = ((size_t)(entry[7] & 15U) << 16) | ((size_t)entry[8] << 8) | entry[9];
        count = (((size_t)entry[12] << 8) | entry[13]) + 1U;
        if (!eng->sal_decoded_samples[tone] ||
            eng->sal_decoded_sample_count[tone] != (int)count ||
            start > (size_t)eng->sal_tone_bank_bytes ||
            count > ((size_t)eng->sal_tone_bank_bytes - start) / width) return 0;
        for (j = 0; j < count; ++j) {
            const unsigned char *sample = data + base + start + j * width;
            int value;
            if (width == 1) value = (sample[0] < 128 ? sample[0] : (int)sample[0] - 256) * 256;
            else {
                value = ((int)sample[0] << 8) | sample[1];
                if (value >= 32768) value -= 65536;
            }
            if (eng->sal_decoded_samples[tone][j] != value) return 0;
        }
    }
    return 1;
}

static void test_optional_real_sal_corpus_profile(void) {
    const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *home = getenv("HOME");
    int seen = 0;
    int profiled = 0;
    int level;

    if ((!data_dir || data_dir[0] == '\0') &&
        (!home || home[0] == '\0')) return;
    for (level = 0; level < 16; ++level) {
        char sal_path[512];
        char map_path[512];
        FILE *sal_fp;
        FILE *map_fp;
        long sal_size;
        long map_size;
        unsigned char *sal_data;
        unsigned char *map_data;
        Nexus_SoundEngine eng;
        Nexus_SfxRuntimeReceipt receipt;

        if (data_dir && data_dir[0]) {
            snprintf(sal_path, sizeof(sal_path),
                     "%s/SNDLEV%02d.SAL", data_dir, level);
            snprintf(map_path, sizeof(map_path),
                     "%s/SNDLEV%02d.MAP", data_dir, level);
        } else {
            snprintf(sal_path, sizeof(sal_path),
                     "%s/.firestaff/data/nexus/SNDLEV%02d.SAL", home, level);
            snprintf(map_path, sizeof(map_path),
                     "%s/.firestaff/data/nexus/SNDLEV%02d.MAP", home, level);
        }
        sal_fp = fopen(sal_path, "rb");
        map_fp = fopen(map_path, "rb");
        if (!sal_fp || !map_fp) {
            if (sal_fp) fclose(sal_fp);
            if (map_fp) fclose(map_fp);
            continue;
        }
        if (fseek(sal_fp, 0, SEEK_END) != 0 ||
            fseek(map_fp, 0, SEEK_END) != 0) {
            fclose(sal_fp);
            fclose(map_fp);
            continue;
        }
        sal_size = ftell(sal_fp);
        map_size = ftell(map_fp);
        if (sal_size <= 0 || sal_size > 1000000L ||
            map_size <= 0 || map_size > 1024L ||
            fseek(sal_fp, 0, SEEK_SET) != 0 ||
            fseek(map_fp, 0, SEEK_SET) != 0) {
            fclose(sal_fp);
            fclose(map_fp);
            continue;
        }
        sal_data = (unsigned char *)malloc((size_t)sal_size);
        map_data = (unsigned char *)malloc((size_t)map_size);
        if (!sal_data || !map_data) {
            free(sal_data);
            free(map_data);
            fclose(sal_fp);
            fclose(map_fp);
            continue;
        }
        if (fread(sal_data, 1, (size_t)sal_size, sal_fp) != (size_t)sal_size ||
            fread(map_data, 1, (size_t)map_size, map_fp) != (size_t)map_size) {
            free(sal_data);
            free(map_data);
            fclose(sal_fp);
            fclose(map_fp);
            continue;
        }
        fclose(sal_fp);
        fclose(map_fp);

        seen++;
        memset(&eng, 0, sizeof(eng));
        memset(&receipt, 0, sizeof(receipt));
        CHECK(nexus_sound_init(&eng) == 0, "real SAL sound engine initializes");
        CHECK(nexus_sound_load_level(&eng,
                                     level,
                                     sal_data,
                                     (int)sal_size,
                                     map_data,
                                     (int)map_size) == 0,
              "real SAL/MAP corpus load succeeds");
        CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
              "real SAL/MAP corpus receipt emits");
        CHECK(eng.sal_decode_ready == 1 &&
              eng.sal_decoded_tone_count == eng.sal_tone_entry_count &&
              eng.sal_decoded_tone_count > 4 &&
              eng.sal_decoded_samples[4] != NULL &&
              eng.sal_decoded_sample_count[4] > 0,
              "SAL DataID 0 memory-backed tones materialize as bounded PCM");
        CHECK(check_retail_pcm_samples(&eng, sal_data, (size_t)sal_size),
              "every decoded PCM sample matches its retail descriptor");
        if (level == 0) {
            CHECK(eng.sal_decoded_sample_count[4] == 2710 &&
                  eng.sal_decoded_samples[4][0] == (int16_t)0xfff1 &&
                  eng.sal_decoded_samples[4][1] == (int16_t)0xffc6,
                  "SAL 16-bit source keeps retail big-endian sample order");
            CHECK(eng.sal_decoded_sample_count[12] == 1463,
                  "SAL 8-bit source keeps its bounded sample count");
            CHECK(eng.sal_decoded_samples[12] != NULL &&
                  eng.sal_decoded_samples[12][0] == (int16_t)0x1200 &&
                  eng.sal_decoded_samples[12][1] == (int16_t)0x1200,
                  "SAL 8-bit source expands signed samples deterministically");
        }
        if (receipt.sal_package_profile_supported) {
            profiled++;
            CHECK(receipt.sal_tone_bank_directory_supported == 1 &&
                  receipt.sal_tone_entry_count_decoded ==
                      receipt.sal_tone_entry_count &&
                  receipt.sal_tone_entry_count > 4 &&
                  receipt.sal_tone_pcm8_count + receipt.sal_tone_pcm16_count ==
                      receipt.sal_tone_entry_count - 4 &&
                  receipt.sal_tone_memory_source_count > 0 &&
                  receipt.sal_tone_sample_payload_offset >= 0 &&
                  receipt.sal_tone_sample_payload_bytes > 0,
                  "DMWeb SAL DataID 0 tone-bank directory decodes real entries");
            CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_UNSUPPORTED_DECODE &&
                  receipt.blocks_real_sfx_playback == 1 &&
                  receipt.sal_container_preamble_supported == 1 &&
                  receipt.sal_payload_offset == 8 &&
                  receipt.sal_opaque_payload_size == sal_size - 8 &&
                  receipt.sal_word_count == (int)(sal_size / 2) &&
                  receipt.sal_nonzero_byte_count > 0 &&
                  receipt.sal_last_nonzero_offset >=
                      receipt.sal_first_nonzero_offset &&
                  receipt.map_event_count == 0 &&
                  receipt.map_mapped_event_count == 0 &&
                  receipt.map_first_sample_index == -1 &&
                  receipt.map_last_sample_index == -1 &&
                  receipt.map_record_table_supported == 1 &&
                  receipt.map_record_count > 0 &&
                  receipt.map_record_terminator_offset > 0 &&
                  receipt.map_min_record_event >= 0 &&
                  receipt.map_max_record_event >=
                      receipt.map_min_record_event &&
                  receipt.map_record_event_span ==
                      receipt.map_max_record_event -
                          receipt.map_min_record_event + 1 &&
                  receipt.map_unique_record_event_count > 0 &&
                  receipt.map_duplicate_record_event_count >= 0 &&
                  receipt.map_has_duplicate_record_events ==
                      (receipt.map_duplicate_record_event_count > 0 ? 1 : 0) &&
                  receipt.map_out_of_bounds_record_count == 0 &&
                  receipt.map_max_record_end > 0 &&
                  receipt.map_total_record_bytes > 0 &&
                  receipt.map_header_distinct_byte_count > 0 &&
                  receipt.map_first_window_checksum16 >= 0 &&
                  receipt.map_last_window_checksum16 >= 0,
                  "real SAL/SFX record receipt consumes package without playback");
            nexus_sound_play(&eng, NEXUS_SFX_PIT_FALL);
            CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0 &&
                  receipt.last_event_record_found == 0 &&
                  receipt.last_event_sal_offset == -1 &&
                  receipt.last_event_sal_size == 0,
                  "real MAP records stay unbound from host SFX requests");
        }
        nexus_sound_shutdown(&eng);
        free(sal_data);
        free(map_data);
    }
    if (data_dir && data_dir[0])
        CHECK(seen == 16, "configured retail corpus contains all 16 SAL/MAP pairs");
    if (seen > 0) {
        CHECK(profiled == seen, "all staged real SAL files profile");
        printf("Verified diagnostic PCM for %d retail SAL banks\n", seen);
    }
}

static void test_optional_real_sal_layout_provenance(void) {
    const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    const char *home = getenv("HOME");
    unsigned char *base = NULL;
    size_t base_size = 0;
    size_t shared_prefix = 0;
    long file_size;
    int level;
    int banks = 0;
    char base_path[512];
    char dm_path[512];
    FILE *fp;

    if ((!data_dir || data_dir[0] == '\0') &&
        (!home || home[0] == '\0')) return;
    if (data_dir && data_dir[0]) {
        snprintf(base_path, sizeof(base_path), "%s/SNDLEV00.SAL", data_dir);
    } else {
        snprintf(base_path, sizeof(base_path),
                 "%s/.firestaff/data/nexus/SNDLEV00.SAL", home);
    }
    fp = fopen(base_path, "rb");
    if (!fp || fseek(fp, 0, SEEK_END) != 0 ||
        (file_size = ftell(fp)) <= 0 || fseek(fp, 0, SEEK_SET) != 0) {
        if (fp) fclose(fp);
        return;
    }
    base_size = (size_t)file_size;
    base = (unsigned char *)malloc(base_size);
    if (!base || fread(base, 1, base_size, fp) != base_size) {
        free(base);
        fclose(fp);
        return;
    }
    fclose(fp);
    shared_prefix = base_size;

    for (level = 0; level < 16; ++level) {
        char sal_path[512];
        unsigned char *data;
        size_t size;
        size_t limit;
        size_t offset;

        if (data_dir && data_dir[0]) {
            snprintf(sal_path, sizeof(sal_path),
                     "%s/SNDLEV%02d.SAL", data_dir, level);
        } else {
            snprintf(sal_path, sizeof(sal_path),
                     "%s/.firestaff/data/nexus/SNDLEV%02d.SAL", home, level);
        }
        fp = fopen(sal_path, "rb");
        if (!fp || fseek(fp, 0, SEEK_END) != 0 ||
            (file_size = ftell(fp)) <= 0 || fseek(fp, 0, SEEK_SET) != 0) {
            if (fp) fclose(fp);
            free(base);
            return;
        }
        size = (size_t)file_size;
        data = (unsigned char *)malloc(size);
        if (!data || fread(data, 1, size, fp) != size) {
            free(data);
            fclose(fp);
            free(base);
            return;
        }
        fclose(fp);
        limit = size < base_size ? size : base_size;
        for (offset = 0; offset < limit && data[offset] == base[offset]; ++offset) {
        }
        if (offset < shared_prefix) shared_prefix = offset;
        ++banks;
        free(data);
    }

    CHECK(banks == 16 && shared_prefix == NEXUS_SAL_EXB_SHARED_PREFIX_BYTES,
          "all real SAL banks share the bounded EXB prefix before level variation");
    free(base);

    /* DM.BIN's original SNDLEV pointer table starts at file offset 0x3bd94.
     * Each big-endian pointer names SNDLEV01 through SNDLEV15 in the image's
     * 0x06010000 address space. This proves the level-bank lookup provenance,
     * not any sample frame or codec field. */
    if (data_dir && data_dir[0]) {
        snprintf(dm_path, sizeof(dm_path), "%s/DM.BIN", data_dir);
    } else {
        snprintf(dm_path, sizeof(dm_path), "%s/.firestaff/data/nexus/DM.BIN", home);
    }
    fp = fopen(dm_path, "rb");
    if (!fp || fseek(fp, NEXUS_DM_BIN_SNDLEV_POINTER_TABLE_OFFSET, SEEK_SET) != 0) {
        if (fp) fclose(fp);
        return;
    }
    for (level = 1; level <= 15; ++level) {
        unsigned char pointer_bytes[4];
        unsigned int address;
        unsigned int file_offset;
        char expected[16];
        char actual[10];

        if (fread(pointer_bytes, 1, sizeof(pointer_bytes), fp) !=
            sizeof(pointer_bytes)) {
            fclose(fp);
            return;
        }
        address = read_u32_be(pointer_bytes);
        file_offset = address - NEXUS_DM_BIN_IMAGE_BASE;
        snprintf(expected, sizeof(expected), "SNDLEV%02d", level);
        CHECK(address == NEXUS_DM_BIN_SNDLEV_FIRST_STRING_ADDRESS +
                         (unsigned int)(level - 1) * 12u &&
              fseek(fp, (long)file_offset, SEEK_SET) == 0 &&
              fread(actual, 1, 9, fp) == 9 &&
              memcmp(actual, expected, 9) == 0,
              "DM.BIN SNDLEV table resolves the original level-bank name");
        if (fseek(fp, NEXUS_DM_BIN_SNDLEV_POINTER_TABLE_OFFSET +
                      (long)level * 4L, SEEK_SET) != 0) {
            fclose(fp);
            return;
        }
    }
    fclose(fp);
}

static void test_optional_real_sddrvs_engine_provenance(void) {
    const char *data_dir = getenv("FIRESTAFF_NEXUS_DATA_DIR");
    Nexus_V1_Engine engine;

    if (!data_dir || !data_dir[0]) return;
    memset(&engine, 0, sizeof(engine));
    if (nexus_v1_init(&engine, data_dir) != 0) {
        return;
    }
    CHECK(engine.sound_driver_source.canonical_hash_verified == 1,
          "real Nexus engine binds the canonical SDDRVS source");
    CHECK(engine.sound_driver_disassembly_receipt.valid == 1 &&
          engine.sound_driver_disassembly_receipt.source_size == 26610U &&
          engine.sound_driver_disassembly_receipt.code_entry_offset == 0x1000U &&
          engine.sound_driver_disassembly_receipt.command_dispatch_offset == 0x1c08U &&
          engine.sound_driver_disassembly_receipt.command_jump_table_offset == 0x1c2aU &&
          engine.sound_driver_disassembly_receipt.command_jump_table_count == 16U &&
          engine.sound_driver_disassembly_receipt.command_handler_offset == 0x2220U &&
          engine.sound_driver_disassembly_receipt.command_handler_runtime_pc == 0x3224U &&
          engine.sound_driver_disassembly_receipt.command_handler_valid_command_limit == 0x12U &&
          engine.sound_driver_disassembly_receipt.command_handler_state_offset == 0x187eU &&
          engine.sound_driver_disassembly_receipt.command_handler_channel_stride == 0x20U &&
          engine.sound_driver_disassembly_receipt.command_handler_scsp_register_offset == 0x17U &&
          engine.sound_driver_disassembly_receipt.command_handler_return_offset == 0x223cU &&
          engine.sound_driver_disassembly_receipt.pcm_voice_handler_offset == 0x1f0eU &&
          engine.sound_driver_disassembly_receipt.m68k_instruction_stream_proven &&
          engine.sound_driver_disassembly_receipt.command_dispatch_proven &&
          engine.sound_driver_disassembly_receipt.command_handler_proven &&
          engine.sound_driver_disassembly_receipt.pcm_voice_register_route_proven,
          "real Nexus engine carries the verified SDDRVS 68k corridors");
    CHECK(engine.sound_driver_disassembly_receipt.event_dispatch_proven == 0 &&
          engine.sound_driver_disassembly_receipt.playback_permitted == 0,
          "SDDRVS structure proof does not open event dispatch or playback");
    nexus_v1_shutdown(&engine);
}

static void test_mismatched_assets_block_playback(void) {
    Nexus_SoundEngine eng;
    Nexus_SfxRuntimeReceipt receipt;
    static const unsigned char sal_data[12] = {0};
    static const unsigned char map_data[12] = {0};

    memset(&eng, 0, sizeof(eng));
    memset(&receipt, 0, sizeof(receipt));
    CHECK(nexus_sound_init(&eng) == 0, "sound engine initializes");
    CHECK(nexus_sound_load_level(&eng,
                                 1,
                                 sal_data,
                                 (int)sizeof(sal_data),
                                 map_data,
                                 (int)sizeof(map_data)) == 0,
          "mismatched SAL/MAP load succeeds for receipt");
    CHECK(nexus_sound_level_runtime_receipt(&eng, &receipt) == 0,
          "mismatched sound runtime receipt emits");
    CHECK(receipt.status == NEXUS_SFX_RUNTIME_BLOCKED_ASSET_MISMATCH,
          "wrong-size SAL/MAP blocks runtime SFX");
    CHECK(receipt.sal_receipt.receipt_class ==
              NEXUS_V1_AUDIO_RECEIPT_SIZE_MISMATCH &&
          receipt.map_receipt.receipt_class ==
              NEXUS_V1_AUDIO_RECEIPT_SIZE_MISMATCH,
          "runtime receipt preserves size mismatch classes");
    nexus_sound_shutdown(&eng);
}

int main(void) {
    test_music_mute_stops_transport();
    test_audio_decode_capability_stays_fail_closed();
    test_event_dispatch_stays_capture_gated_at_init();
    test_level_cd_selector_stays_unbound();
    test_cd_selection_is_not_playback_readiness();
    test_missing_assets_block_playback();
    test_size_matched_assets_block_decode();
    test_sal_package_profile_blocks_playback();
    test_sal_container_preamble_stays_opaque();
    test_sfx_map_record_table_receipt();
    test_sfx_map_duplicate_event_receipt();
    test_engine_raw_map_window_handoff_stays_opaque();
    test_mismatched_assets_block_playback();
    test_canonical_source_handoff_stays_decode_blocked();
    test_optional_real_sal_corpus_profile();
    test_optional_real_sal_layout_provenance();
    test_optional_real_sddrvs_engine_provenance();
    if (g_failures) {
        printf("test_nexus_v1_sound_runtime_receipt: %d failure(s)\n",
               g_failures);
        return 1;
    }
    puts("test_nexus_v1_sound_runtime_receipt: PASS");
    return 0;
}
