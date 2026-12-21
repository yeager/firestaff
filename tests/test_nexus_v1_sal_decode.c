
#include "nexus_v1_sound.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

static int tests_run = 0;

static void test_decode_empty(void) {
    Nexus_SoundEngine eng;
    nexus_sound_init(&eng);
    assert(nexus_sound_decode_sal(&eng) == 0);
    assert(eng.sal_decode_ready == 0);
    nexus_sound_shutdown(&eng);
    tests_run++;
}

static void test_decode_null(void) {
    assert(nexus_sound_decode_sal(NULL) == 0);
    tests_run++;
}

/* A bounded descriptor fixture exercises signed conversion and malformed
 * bank bounds. It is not game audio and never enters the playback route. */
static void test_pcm_conversion_bounds(void) {
    Nexus_SoundEngine eng;
    unsigned char bank[112] = {0};
    nexus_sound_init(&eng);
    bank[9] = 16; bank[11] = 52; /* directory entries 4 and 5 */
    bank[16 + 7] = 0x10; bank[16 + 9] = 100;
    bank[16 + 13] = 3;
    bank[52 + 9] = 104; bank[52 + 13] = 1;
    bank[100] = 0x80; bank[101] = 0xff; bank[102] = 0; bank[103] = 0x7f;
    bank[104] = 0x80; bank[105] = 0; bank[106] = 0x7f; bank[107] = 0xff;
    eng.sal_data = bank;
    eng.sal_size = sizeof(bank);
    eng.sal_tone_bank_directory_supported = 1;
    eng.sal_tone_entry_count = 6;
    eng.sal_tone_bank_offset = 0;
    eng.sal_tone_bank_bytes = sizeof(bank);
    assert(nexus_sound_decode_sal(&eng));
    assert(eng.sal_decoded_sample_count[4] == 4);
    assert(eng.sal_decoded_samples[4][0] == -32768);
    assert(eng.sal_decoded_samples[4][1] == -256);
    assert(eng.sal_decoded_samples[4][2] == 0);
    assert(eng.sal_decoded_samples[4][3] == 32512);
    assert(eng.sal_decoded_samples[5][0] == -32768);
    assert(eng.sal_decoded_samples[5][1] == 32767);
    eng.sal_tone_bank_offset = 1;
    assert(!nexus_sound_decode_sal(&eng));
    assert(!eng.sal_decode_ready && !eng.sal_decoded_samples[4]);
    eng.sal_tone_bank_offset = 0;
    eng.sal_tone_bank_bytes = 8;
    assert(!nexus_sound_decode_sal(&eng));
    eng.sal_data = NULL; /* The fixture is owned by this test. */
    nexus_sound_shutdown(&eng);
    tests_run++;
}

static void test_mix_empty(void) {
    Nexus_SoundEngine eng;
    int16_t buf[64];
    nexus_sound_init(&eng);
    memset(buf, 0x7f, sizeof(buf));
    assert(nexus_sound_mix(&eng, buf, 64) == 64);
    assert(buf[0] == 0);
    assert(buf[63] == 0);
    nexus_sound_shutdown(&eng);
    tests_run++;
}

static void test_mix_null(void) {
    int16_t buf[16];
    assert(nexus_sound_mix(NULL, buf, 16) == 0);
    tests_run++;
}

static void test_voice_limit(void) {
    Nexus_SoundEngine eng;
    int i;
    nexus_sound_init(&eng);
    for (i = 0; i < NEXUS_SOUND_MAX_VOICES + 2; i++) {
        eng.voices[i % NEXUS_SOUND_MAX_VOICES].active = 1;
    }
    nexus_sound_shutdown(&eng);
    tests_run++;
}

static void test_cd_callbacks(void) {
    Nexus_SoundEngine eng;
    nexus_sound_init(&eng);
    assert(eng.cd_play_callback == NULL);
    assert(eng.cd_stop_callback == NULL);
    nexus_sound_set_cd_callbacks(&eng, NULL, NULL, NULL);
    assert(eng.cd_play_callback == NULL);
    nexus_sound_shutdown(&eng);
    tests_run++;
}

static void test_event_name(void) {
    assert(strcmp(nexus_sound_event_name(NEXUS_SFX_FOOTSTEP), "HOST_EVENT") == 0);
    assert(strcmp(nexus_sound_event_name(NEXUS_SFX_DOOR_OPEN), "HOST_EVENT") == 0);
    assert(strcmp(nexus_sound_event_name(NEXUS_SFX_NONE), "UNKNOWN") == 0);
    tests_run++;
}

int main(void) {
    test_decode_empty();
    test_decode_null();
    test_pcm_conversion_bounds();
    test_mix_empty();
    test_mix_null();
    test_voice_limit();
    test_cd_callbacks();
    test_event_name();

    printf("ok: Nexus SAL decode tests passed (%d tests)\n", tests_run);
    return 0;
}
