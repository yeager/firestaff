/* test_dm2_v1_sound_playback_sdl.c — DM2-008 audible playback backend.
 *
 * Verifies voice allocation, PCM decode, and real SDL3 playback of samples
 * decoded from verified GRAPHICS.DAT audio raw entries, behind the fail-closed
 * contract: nothing plays unless the sample decodes from a verified GDAT
 * entry and the SDL backend reports ready.  Runs headless with
 * SDL_AUDIODRIVER=dummy (set by the ctest environment); skips only when no
 * explicit DM2 corpus is selected.
 *
 * Source: skproject/SKWIN/SkwinSDL.cpp (OpenAudio 6000 Hz, MAX_SB = 16,
 * sdlAudMix), SKULLWIN/c_sound.cpp:256-308 (R_928 metric).
 */

#include "dm2_v1_asset_loader.h"
#include "dm2_v1_sound.h"
#include "dm2_v1_sound_sdl_backend.h"
#include "firestaff_zip_extract.h"
#include "firestaff_audio_device.h"

/* Assertions invoke runtime operations, including in Release builds. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

#if !defined(__STDC_VERSION__) || __STDC_VERSION__ < 201112L
#error "This test requires C11 or later."
#endif

static int load_graphics_dat(uint8_t **graphics, size_t *graphics_size)
{
    const char *archive = getenv("FIRESTAFF_DM2_DOS_ARCHIVE");

    if (!archive || !archive[0] || !graphics || !graphics_size) {
        return -1;
    }
    *graphics = NULL;
    *graphics_size = 0u;
    return firestaff_zip_extract_by_suffix(archive, "data/graphics.dat",
                                            graphics, graphics_size) == 0 &&
           *graphics && *graphics_size;
}

/* Find the loadable SOUND entry with the smallest payload (fast completion)
 * and the one with the largest payload (slow completion for voice-exhaustion
 * checks). */
static int find_sound_entries(const DM2_V1_AssetLoader *loader,
                              uint8_t *small_cat, uint8_t *small_idx,
                              uint8_t *small_field, uint32_t *small_len,
                              uint8_t *large_cat, uint8_t *large_idx,
                              uint8_t *large_field, uint32_t *large_len)
{
    DM2_V1_GdatEntryIterator iterator;
    DM2_V1_GdatEntryQueryReceipt entry;
    int found = 0;

    memset(&iterator, 0, sizeof(iterator));
    iterator.category_first = 0;
    iterator.category_last = DM2_GDAT_CATEGORY_LIMIT;
    iterator.index_filter = -1;
    iterator.type_filter = DM2_GDAT_ENTRY_TYPE_SOUND;
    iterator.field_filter = -1;
    while (dm2_v1_query_next_gdat_entry(loader, &iterator, &entry)) {
        if (!entry.loadable_raw || entry.raw_length <= 2u) continue;
        if (!found || entry.raw_length - 2u < *small_len) {
            *small_cat = entry.category;
            *small_idx = entry.index;
            *small_field = entry.field;
            *small_len = entry.raw_length - 2u;
        }
        if (!found || entry.raw_length - 2u > *large_len) {
            *large_cat = entry.category;
            *large_idx = entry.index;
            *large_field = entry.field;
            *large_len = entry.raw_length - 2u;
        }
        found = 1;
    }
    return found;
}

static int wait_for_voice_idle(unsigned voice, int timeout_ms)
{
    int waited = 0;
    while (waited < timeout_ms) {
        if (!dm2_v1_sound_voice_active(voice)) return 1;
        SDL_Delay(10);
        waited += 10;
    }
    return 0;
}

int main(void)
{
    uint8_t *graphics = NULL;
    size_t graphics_size = 0u;
    DM2_V1_AssetLoader loader;
    DM2_V1_SoundPlaybackBackend backend;
    DM2_V1_SoundPlaybackReceipt play;
    uint8_t small_cat = 0, small_idx = 0, small_field = 0;
    uint8_t large_cat = 0, large_idx = 0, large_field = 0;
    uint32_t small_len = 0u, large_len = 0u;
    uint64_t frames_before;
    uint8_t *small_pcm = NULL;
    uint32_t non_silent_samples = 0u;
    unsigned i;
    int failures = 0;
    int raw_id;
    int load_result;
    char selected_device_name[256];

    load_result = load_graphics_dat(&graphics, &graphics_size);
    if (load_result < 0) {
        puts("SKIP: FIRESTAFF_DM2_DOS_ARCHIVE is not set");
        return 0;
    }
    if (load_result == 0) {
        fputs("FAIL: selected DM2 data root does not contain readable original GRAPHICS.DAT\n",
              stderr);
        return 1;
    }

    memset(&loader, 0, sizeof(loader));
    if (dm2_v1_asset_loader_init(&loader, graphics, graphics_size) != 0) {
        fputs("FAIL: canonical DM2 GRAPHICS.DAT was not accepted\n", stderr);
        failures = 1;
        goto done;
    }
    if (!find_sound_entries(&loader, &small_cat, &small_idx, &small_field,
                            &small_len, &large_cat, &large_idx, &large_field,
                            &large_len)) {
        puts("SKIP: no loadable SOUND entries in local GRAPHICS.DAT");
        goto done;
    }

    dm2_v1_sound_bind_gdat_loader(&loader, 1);
    small_pcm = (uint8_t *)malloc((size_t)small_len);
    if (!small_pcm || !dm2_v1_sound_decode_gdat_pcm(
            small_cat, small_idx, small_field, small_pcm,
            (size_t)small_len, NULL)) {
        fputs("FAIL: selected original DM2 sound entry did not decode\n", stderr);
        failures = 1;
        goto done;
    }
    for (i = 0; i < small_len; ++i)
        if (small_pcm[i] != 0x80u) ++non_silent_samples;
    free(small_pcm);
    small_pcm = NULL;
    if (non_silent_samples == 0u) {
        fputs("FAIL: selected original DM2 sound entry decodes to silence\n",
              stderr);
        failures = 1;
        goto done;
    }

    /* Fail-closed before any backend binding. */
    assert(dm2_v1_sound_play_gdat_entry(small_cat, small_idx, small_field,
                                        127, &play) == 0);
    assert(play.rejected_no_backend);

    assert(SDL_InitSubSystem(SDL_INIT_AUDIO));
    {
        int count = 0;
        SDL_AudioDeviceID* devices = SDL_GetAudioPlaybackDevices(&count);
        const char* name;
        assert(devices && count > 0);
        name = SDL_GetAudioDeviceName(devices[0]);
        assert(name && name[0]);
        snprintf(selected_device_name, sizeof(selected_device_name), "%s", name);
        Firestaff_AudioDevice_SetPreferredName(NULL);
        assert(Firestaff_AudioDevice_ResolvePlayback() == SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK);
        {
            const char* missing = "Firestaff unavailable playback-device probe";
            int device_index;
            for (device_index = 0; device_index < count; ++device_index)
                assert(strcmp(SDL_GetAudioDeviceName(devices[device_index]), missing) != 0);
            Firestaff_AudioDevice_SetPreferredName(missing);
            assert(Firestaff_AudioDevice_ResolvePlayback() == SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK);
        }
        Firestaff_AudioDevice_SetPreferredName(selected_device_name);
        assert(Firestaff_AudioDevice_ResolvePlayback() == devices[0]);
        SDL_free(devices);
    }
    /* Bind the real SDL3 backend (SDL_AUDIODRIVER=dummy from ctest). */
    dm2_v1_sound_sdl_backend_describe(&backend);
    dm2_v1_sound_bind_playback_backend(&backend);
    assert(dm2_v1_sound_sdl_backend_set_volumes(64, 32));
    assert(dm2_v1_sound_sdl_backend_get_gain() == 0.125f);
    /* Open before queueing the authentic voice so gain/host-pause checks
     * cannot race this corpus's shortest sample completing. */
    assert(backend.open(backend.ctx));
    assert(strcmp(SDL_GetAudioDeviceName(
               dm2_v1_sound_sdl_backend_playback_device()), selected_device_name) == 0);
    assert(dm2_v1_sound_sdl_backend_get_gain() == 0.125f);
    assert(dm2_v1_sound_sdl_backend_set_host_paused(1));

    /* ── Voice 1: full audible playback of the smallest verified entry ── */
    assert(dm2_v1_sound_play_gdat_entry(small_cat, small_idx, small_field,
                                        127, &play) == 1);
    assert(play.valid && play.playback_started);
    assert(play.voice_slot == 0u);
    assert(play.volume == 127u);
    assert(play.attenuation == 127u); /* R_928: dx == dy == 0 keeps volume */
    assert(play.sample_count == small_len);
    assert(dm2_v1_sound_sdl_backend_is_ready());
    assert(dm2_v1_sound_sdl_backend_started_voice_count() == 1u);
    frames_before = dm2_v1_sound_sdl_backend_mixed_frames();
    assert(dm2_v1_sound_voice_active(play.voice_slot));
    {
        static const int master[] = {0, 128, -1, 256, 64};
        static const int sfx[] = {128, 0, 256, 256, 32};
        static const float expected[] = {0.0f, 0.0f, 0.0f, 1.0f, 0.125f};
        unsigned check;
        for (check = 0; check < sizeof(expected) / sizeof(expected[0]); ++check) {
            assert(dm2_v1_sound_sdl_backend_set_volumes(master[check], sfx[check]));
            assert(dm2_v1_sound_sdl_backend_get_gain() == expected[check]);
            SDL_Delay(20U);
            assert(dm2_v1_sound_voice_active(play.voice_slot));
            assert(dm2_v1_sound_sdl_backend_mixed_frames() == frames_before);
            assert(dm2_v1_sound_sdl_backend_started_voice_count() == 1U);
        }
        /* Verify muting changes gain without discarding the source voice. */
        assert(dm2_v1_sound_sdl_backend_set_volumes(128, 0));
        assert(dm2_v1_sound_sdl_backend_set_host_paused(0));
    }
    SDL_Delay(20U);
    assert(dm2_v1_sound_voice_active(play.voice_slot));
    assert(dm2_v1_sound_sdl_backend_set_volumes(128, 128));
    /* The dummy driver consumes in real time.  Restore audible gain before
     * the remaining authentic source PCM reaches the playback device. */
    assert(wait_for_voice_idle(play.voice_slot, 5000));
    assert(dm2_v1_sound_sdl_backend_mixed_frames() > frames_before);
    assert(dm2_v1_sound_sdl_backend_set_volumes(128, 128));

    /* ── Legacy sound_id play path resolves the raw binding from GDAT ── */
    {
        DM2_V1_SoundPcmReceipt pcm;
        assert(dm2_v1_sound_decode_gdat_pcm(small_cat, small_idx, small_field,
                                            NULL, 0u, &pcm) == 1);
        raw_id = (int)pcm.raw_index;
    }
    assert(dm2_v1_sound_play(raw_id, 100) == raw_id);
    assert(wait_for_voice_idle(0, 5000));
    /* Unresolvable ids stay fail-closed even with backend + loader. */
    assert(dm2_v1_sound_play(-1, 100) == -1);
    assert(dm2_v1_sound_play(0, 100) == -1);

    /* ── Positional playback uses the source R_928 attenuation ── */
    assert(dm2_v1_sound_play_gdat_entry_positional(small_cat, small_idx,
                                                   small_field, 80, 4, 4,
                                                   &play) == 1);
    assert(play.attenuation == 16u); /* R_928(80, 4, 4) per c_sound.cpp:256 */
    assert(wait_for_voice_idle(play.voice_slot, 5000));
    assert(dm2_v1_sound_play_positional(raw_id, 4, 4, 0, 0) == raw_id);
    assert(wait_for_voice_idle(0, 5000));

    /* ── Voice allocation: MAX_SB = 16 voices, no stealing ── */
    for (i = 0; i < DM2_V1_SOUND_VOICE_MAX; ++i) {
        assert(dm2_v1_sound_play_gdat_entry(large_cat, large_idx, large_field,
                                            127, &play) == 1);
        assert(play.voice_slot == i);
    }
    /* 17th request finds no free voice and fails closed. */
    assert(dm2_v1_sound_play_gdat_entry(large_cat, large_idx, large_field,
                                        127, &play) == 0);
    assert(play.valid && play.rejected_no_free_voice);
    assert(!play.playback_started);
    assert(dm2_v1_sound_sdl_backend_started_voice_count() ==
           1u + 1u + 1u + 1u + DM2_V1_SOUND_VOICE_MAX);

    /* stop_all frees every voice; allocation restarts at slot 0. */
    dm2_v1_sound_stop_all_voices();
    for (i = 0; i < DM2_V1_SOUND_VOICE_MAX; ++i)
        assert(!dm2_v1_sound_voice_active(i));
    /* DOS food/water fallback: source GEN2 field/index arguments must
     * select the retail GDAT row and reach the real SDL playback backend. */
    {
        DM2_V1_GdatSoundEntryReceipt mouth_entry;
        DM2_V1_SoundQueueState mouth_queue;
        DM2_V1_SoundQueueEnv mouth_env;
        DM2_V1_SoundQueueReceipt mouth_sound;
        DM2_V1_SoundPlayReceipt mouth_play;
        uint16_t mouth_index = 0u;
        memset(&mouth_entry, 0, sizeof(mouth_entry));
        assert(dm2_v1_gdat_sound_entry_receipt(&loader, 0x16, 0xfe, 0x83,
                                                0, 0, &mouth_entry) == 1);
        assert(mouth_entry.accepted && mouth_entry.raw_length > 2u);
        dm2_v1_sound_queue_state_init(&mouth_queue, 1u);
        assert(dm2_v1_sound_queue_sound9(&mouth_queue, 0x16, (int8_t)0xfe,
                                         (int8_t)0x83, -1,
                                         &mouth_index) == 1);
        mouth_queue.ssound[0].w_00 = 0;
        mouth_queue.ssound[0].w_05 = (int16_t)mouth_entry.raw_index;
        memset(&mouth_env, 0, sizeof(mouth_env));
        mouth_env.current_map = 0;
        mouth_env.gate_map_a = 0;
        memset(&mouth_sound, 0, sizeof(mouth_sound));
        assert(dm2_v1_sound_queue_noise_gen2(&mouth_queue, 0x16,
               (int8_t)0x83, (int8_t)0xfe, 14, 0, 0, 0, 0x96, 0x80,
               &mouth_env, &mouth_sound) == 1);
        assert(mouth_sound.valid && mouth_sound.play_sound_requested);
        memset(&mouth_play, 0, sizeof(mouth_play));
        assert(dm2_v1_sound_queue_play_sound(&mouth_queue,
               &mouth_queue.positional[mouth_sound.queue_index], 1u,
               &mouth_play) == 1);
        assert(mouth_play.played_count == 1u &&
               !mouth_play.playback_unavailable);
        assert(dm2_v1_sound_sdl_backend_started_voice_count() ==
               1u + 1u + 1u + 1u + DM2_V1_SOUND_VOICE_MAX + 1u);
        dm2_v1_sound_stop_all_voices();
    }
    assert(dm2_v1_sound_play_gdat_entry(small_cat, small_idx, small_field,
                                        127, &play) == 1);
    assert(play.voice_slot == 0u);
    dm2_v1_sound_stop_all_voices();

    assert(dm2_v1_sound_sdl_backend_set_volumes(64, 32));
    dm2_v1_sound_sdl_backend_close();
    assert(dm2_v1_sound_sdl_backend_get_gain() == 0.125f);
    assert((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) != 0u);
    assert(backend.open(backend.ctx));
    assert(dm2_v1_sound_sdl_backend_get_gain() == 0.125f);
    assert((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) != 0u);

    printf("PASS: SDL playback backend verified against real GRAPHICS.DAT "
           "(small entry %u/%u/%u len=%lu, large entry %u/%u/%u len=%lu)\n",
           (unsigned)small_cat, (unsigned)small_idx, (unsigned)small_field,
           (unsigned long)small_len,
           (unsigned)large_cat, (unsigned)large_idx, (unsigned)large_field,
           (unsigned long)large_len);

done:
    free(small_pcm);
    dm2_v1_sound_bind_playback_backend(NULL);
    dm2_v1_sound_sdl_backend_close();
    dm2_v1_sound_bind_gdat_loader(NULL, 0);
    free(graphics);
    return failures;
}
