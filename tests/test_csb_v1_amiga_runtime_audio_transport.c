/* ReDMCSB SOUND.C F0709 transport regression for authenticated Amiga PCM. */
#include "audio_sdl_m11.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#ifndef FIRESTAFF_NO_SDL_AUDIO
#include <SDL3/SDL.h>
#endif

static unsigned int fnv1a(const unsigned char* bytes, int count)
{
    unsigned int hash = 2166136261u;
    int index;
    for (index = 0; index < count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

static int expect(int condition, const char* message)
{
    if (condition) return 1;
    fprintf(stderr, "FAIL: %s\n", message);
    return 0;
}

static int test_exact_paula_period_ratio(void)
{
    static const int periods[] = { 79, 112, 138, 150 };
    unsigned char source[4096];
    float *stereo;
    size_t i;
    int ok = 1;
    for (i = 0u; i < sizeof(source); ++i)
        source[i] = (unsigned char)(i % 127u);
    stereo = (float *)malloc(262144u * 2u * sizeof(float));
    if (!stereo) return 0;
    for (i = 0u; i < sizeof(periods) / sizeof(periods[0]); ++i) {
        const uint64_t denominator =
            (72800u / (unsigned)periods[i]) * (uint64_t)M11_AUDIO_SAMPLE_RATE;
        const size_t expected = (size_t)(
            (sizeof(source) * denominator + 3546895u - 1u) / 3546895u);
        size_t frames = 0u;
        size_t frame;
        ok &= expect(M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                         source, sizeof(source), periods[i], 64u, 32u,
                         stereo, expected, &frames) && frames == expected,
                     "CSB stereo duration follows the exact Paula clock ratio");
        if (frames != expected) continue;
        for (frame = 0u; frame < frames; ++frame) {
            size_t index = (size_t)((uint64_t)frame * 3546895u / denominator);
            float value;
            if (index >= sizeof(source)) {
                ok &= expect(0, "CSB stereo source index stays in range");
                break;
            }
            value = (float)source[index] / 128.0f;
            if (stereo[frame * 2u] != value ||
                stereo[frame * 2u + 1u] != value * 0.5f) {
                ok &= expect(0, "CSB stereo retains fractional source time");
                break;
            }
        }
        ok &= expect(!M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                         source, sizeof(source), periods[i], 64u, 32u,
                         stereo, expected - 1u, &frames) && frames == 0u,
                     "CSB stereo rejects a buffer shorter than the source duration");
    }
    {
        size_t frames = 0u;
        const size_t one = (650u * (uint64_t)M11_AUDIO_SAMPLE_RATE + 3546894u) /
                           3546895u;
        ok &= expect(M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                         source, 1u, 112, 64u, 64u, stereo, one, &frames) &&
                     frames == one && stereo[0] == 0.0f,
                     "one source byte lasts one complete PAL Paula period");
        ok &= expect(!M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                         source, 0u, 112, 64u, 64u, stereo, one, &frames) &&
                     frames == 0u, "empty PCM has no duration");
    }
    free(stereo);
    return ok;
}

/* ANIM.C F1223 and ANIMSND.C F1231 use the direct period 650,
 * independent of F0709's 72800/source-period conversion. */
static int test_enda_pal_period_ratio(void)
{
    static int8_t source[65535];
    static const size_t lengths[] = {1u, 4u, 4096u, 64873u};
    float *stereo = (float *)malloc(262144u * 2u * sizeof(float));
    const uint64_t denominator = 650u * (uint64_t)M11_AUDIO_SAMPLE_RATE;
    int ok = 1;
    if (!stereo) return 0;
    for (size_t i = 0u; i < sizeof(source); ++i) source[i] = (int8_t)(i % 127u);
    for (size_t i = 0u; i < sizeof(lengths) / sizeof(lengths[0]); ++i) {
        size_t frames = 0u;
        size_t expected = (size_t)((lengths[i] * denominator + 3546894u) / 3546895u);
        ok &= expect(M11_Audio_RenderCsbAmigaEndaPcm(source, lengths[i],
                         255u, 127u, stereo, expected, &frames) && frames == expected,
                     "ENDA duration follows the PAL direct device period");
        if (frames == expected) {
            for (size_t f = 0u; f < frames; ++f) {
                size_t index = (size_t)((uint64_t)f * 3546895u / denominator);
                float sample = (float)source[index] / 128.0f;
                if (stereo[2u * f] != sample || stereo[2u * f + 1u] != sample * 0.5f) {
                    ok &= expect(0, "ENDA sample positions follow the PAL clock");
                    break;
                }
            }
        }
        ok &= expect(!M11_Audio_RenderCsbAmigaEndaPcm(source, lengths[i],
                         255u, 127u, stereo, expected - 1u, &frames) && frames == 0u,
                     "ENDA rejects a truncated PAL buffer");
    }
    {
        size_t frames = 0u;
        ok &= expect(!M11_Audio_RenderCsbAmigaEndaPcm(source, 64874u,
                         255u, 127u, stereo, 262144u, &frames) && frames == 0u,
                     "ENDA rejects a duration beyond the frame limit");
    }
    free(stereo);
    return ok;
}

/* F1248/F1240 replaces an active equal-priority ENDA cue. A paused
 * SDL device makes the queued-byte count independent of host timing. */
static int test_enda_replaces_active_cue(void)
{
#ifndef FIRESTAFF_NO_SDL_AUDIO
    M11_AudioState state = {0};
    int8_t first[4096], second[4] = { -128, 0, 127, -1 };
    float rendered[64];
    size_t frames = 0;
    int ok = 1;
    SDL_AudioStream *stream;
    if (!getenv("FIRESTAFF_TEST_CSB_SDL")) return 1;
    memset(first, 0x40, sizeof(first));
    ok &= expect(M11_Audio_Init(&state) && M11_Audio_IsAvailable(&state),
                 "SDL dummy initializes for ENDA replacement");
    if (!ok) { M11_Audio_Shutdown(&state); return 0; }
    ok &= expect(M11_Audio_SetHostPaused(&state, 1), "pause ENDA device");
    ok &= expect(M11_Audio_PlayCsbAmigaEndaPcm(&state, first, sizeof(first),
                     64, 64, fnv1a((const unsigned char *)first, sizeof(first))),
                 "queue first ENDA cue");
    ok &= expect(M11_Audio_RenderCsbAmigaEndaPcm(second, sizeof(second),
                     64, 64, rendered, 32, &frames), "render replacement");
    ok &= expect(M11_Audio_PlayCsbAmigaEndaPcm(&state, second, sizeof(second),
                     64, 64, fnv1a((const unsigned char *)second, sizeof(second))),
                 "queue replacement ENDA cue");
    stream = (SDL_AudioStream *)state.csbAmigaEndaStereoStream;
    ok &= expect(stream && SDL_GetAudioStreamQueued(stream) ==
                     (int)(frames * 2u * sizeof(float)),
                 "replacement discards unplayed previous ENDA samples");
    M11_Audio_Shutdown(&state);
    return ok;
#else
    return 1;
#endif
}

static int test_two_runtime_pairs(void)
{
#ifndef FIRESTAFF_NO_SDL_AUDIO
    M11_AudioState state = {0};
    unsigned char source[8192];
    unsigned int hash;
    int ok = 1;
    if (!getenv("FIRESTAFF_TEST_CSB_SDL")) return 1;
    memset(source, 0x40, sizeof(source));
    hash = fnv1a(source, (int)sizeof(source));
    ok &= expect(M11_Audio_Init(&state) && M11_Audio_IsAvailable(&state),
                 "SDL dummy playback initializes");
    if (!ok) { M11_Audio_Shutdown(&state); return 0; }
    ok &= expect(M11_Audio_SetHostPaused(&state, 1),
                 "host pauses before opening runtime pairs");
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     &state, source, sizeof(source), 112, hash, 48, 16) &&
                 M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     &state, source, sizeof(source), 112, hash, 4, 4),
                 "two simultaneous Amiga sounds are submitted");
    for (int i = 0; i < 2; ++i) {
        SDL_AudioStream *stream = (SDL_AudioStream*)
            state.csbAmigaRuntimeStereoStream[i];
        ok &= expect(stream && SDL_GetAudioStreamQueued(stream) > 0 &&
                     SDL_AudioStreamDevicePaused(stream) &&
                     state.hostResumeCsbAmigaRuntimeStereoStream[i],
                     "each pair owns a paused stream with queued audio");
    }
    ok &= expect(state.csbAmigaRuntimeStereoStream[0] !=
                 state.csbAmigaRuntimeStereoStream[1] &&
                 !state.csbAmigaEndaStereoStream &&
                 state.csbAmigaRuntimeLeftVolume[0] == 48 &&
                 state.csbAmigaRuntimeRightVolume[1] == 4,
                 "runtime pairs overlap independently of cinematic audio");
    /* A paused host cannot drain a pair. The existing transport defers
     * the replacement behind that pair until resume. F0502 ranks pair 0
     * louder, so F0060 selects pair 1. */
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     &state, source, sizeof(source), 112, hash, 12, 12) &&
                 state.csbAmigaRuntimeLeftVolume[0] == 48 &&
                 state.csbAmigaRuntimeLeftVolume[1] == 12 &&
                 state.csbAmigaRuntimeRightVolume[1] == 12,
                 "F0060 selects the weaker occupied pair");
    ok &= expect(M11_Audio_SetVolumes(&state, 64, 128, 128, 128) &&
                 M11_Audio_SetHostPaused(&state, 0),
                 "master gain and host resume apply to both pairs");
    for (int i = 0; i < 2; ++i) {
        SDL_AudioStream *stream = (SDL_AudioStream*)
            state.csbAmigaRuntimeStereoStream[i];
        ok &= expect(stream && !SDL_AudioStreamDevicePaused(stream) &&
                     !state.hostResumeCsbAmigaRuntimeStereoStream[i] &&
                     SDL_GetAudioStreamGain(stream) == 0.5f,
                     "each pair resumes with the updated master gain");
    }
    ok &= expect(M11_Audio_SetHostPaused(&state, 1) &&
                 M11_Audio_SetHostPaused(&state, 0),
                 "active pairs survive host pause and resume");
    M11_Audio_Shutdown(&state);
    ok &= expect(!state.csbAmigaRuntimeStereoStream[0] &&
                 !state.csbAmigaRuntimeStereoStream[1],
                 "shutdown destroys both runtime streams");
    return ok;
#else
    /* The transport is unavailable in builds without SDL. */
    return 1;
#endif
}

int main(void)
{
    M11_AudioState state;
    unsigned char source[] = { 0x80u, 0x00u, 0x7fu, 0xffu };
    int8_t endaSource[] = { INT8_MIN, 0, INT8_MAX, -1 };
    float endaStereo[64];
    float runtimeStereo[64];
    size_t endaFrames = 0u;
    size_t runtimeFrames = 0u;
    unsigned int hash = fnv1a(source, (int)sizeof(source));
    int ok = 1;

    memset(&state, 0, sizeof(state));
    ok &= expect(M11_Audio_Init(&state), "audio state initializes");
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtSourceVolume(
                     &state, source, (int)sizeof(source), 112, hash, 3),
                 "authenticated Amiga PCM accepts at source period");
    ok &= expect(state.csbAmigaRuntimeSoundAccepted &&
                     state.csbAmigaRuntimeSoundByteCount == (int)sizeof(source) &&
                     state.csbAmigaRuntimeSoundPeriod == 112 &&
                     state.csbAmigaRuntimeSoundHash == hash &&
                     state.csbAmigaRuntimePcm.sampleCount > 0,
                 "Amiga source identity and period survive transport");
    /* SOUND.C F0060: 72800/112 = 650 Paula ticks per byte sample.
     * NTSC 3579545/650 = 5506 Hz, so four bytes occupy 17 host samples,
     * not 33 (the former erroneous extra clock division by two). */
    ok &= expect(state.csbAmigaRuntimePcm.sampleCount == 17,
                 "Paula byte cadence is not halved at a DMA word boundary");
    if (state.csbAmigaRuntimePcm.sampleCount == 17) {
        ok &= expect(state.csbAmigaRuntimePcm.samples[0] == -1.0f &&
                     state.csbAmigaRuntimePcm.samples[5] == 0.0f &&
                     state.csbAmigaRuntimePcm.samples[9] == 127.0f / 128.0f &&
                     state.csbAmigaRuntimePcm.samples[16] == -1.0f / 128.0f,
                     "each signed source byte reaches its correct host time");
    }
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtSourceVolume(
                     &state, source, (int)sizeof(source), 79, hash, 1),
                 "Amiga variant-specific period is accepted");
    ok &= expect(state.csbAmigaRuntimeSoundSourceVolume == 1,
                 "Amiga transport retains source volume");
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(
                     &state, source, (int)sizeof(source), 112, hash, 64),
                 "Amiga F0709 Paula full-scale volume accepts source PCM");
    ok &= expect(state.csbAmigaRuntimeSoundSourceVolume == 64,
                 "Amiga F0709 preserves its native 0..64 volume receipt");
    for (int volume = 0; volume <= 64; ++volume) {
        ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(
                         &state, source, (int)sizeof(source), 112, hash, volume) &&
                     state.csbAmigaRuntimeSoundSourceVolume == volume &&
                     state.csbAmigaRuntimeSoundMixerVolume ==
                         (state.sfxVolume * volume + 32) / 64 &&
                     state.csbAmigaRuntimePcm.sampleCount == 17,
                     "native Paula gain retains every level including silence");
    }
    ok &= expect(M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     source, sizeof(source), 112, 64u, 32u,
                     runtimeStereo, 64u, &runtimeFrames) &&
                     runtimeFrames == 17u,
                 "CSB Amiga runtime renderer retains source cadence in stereo");
    if (runtimeFrames == 17u) {
        ok &= expect(runtimeStereo[0] == -1.0f &&
                     runtimeStereo[1] == -0.5f &&
                     runtimeStereo[10] == 0.0f &&
                     runtimeStereo[11] == 0.0f &&
                     runtimeStereo[18] == 127.0f / 128.0f &&
                     runtimeStereo[19] == (127.0f / 128.0f) * 0.5f,
                     "CSB Amiga runtime applies independent left/right Paula gains");
    }
    ok &= expect(!M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     source, sizeof(source), 112, 65u, 32u,
                     runtimeStereo, 64u, &runtimeFrames),
                 "CSB Amiga runtime rejects Paula channel volume above 64");
    ok &= expect(M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
                     &state, source, (int)sizeof(source), 112, hash, 48u, 16u) &&
                     state.csbAmigaRuntimeSoundAccepted &&
                     state.csbAmigaRuntimeSoundSourceVolume == 32,
                 "CSB Amiga runtime playback retains spatial stereo event");
    ok &= expect(!M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(
                     &state, source, (int)sizeof(source), 112, hash, 65),
                 "Amiga F0709 rejects an out-of-domain Paula volume");
    source[0] ^= 0x80u;
    ok &= expect(!M11_Audio_PlayCsbAmigaRuntimePcmAtSourceVolume(
                     &state, source, (int)sizeof(source), 112, hash, 3),
                 "changed Amiga source is rejected without fallback");
    ok &= expect(!state.csbAmigaRuntimeSoundAccepted &&
                     state.csbAmigaRuntimePcm.sampleCount == 0,
                 "rejection clears stale Amiga source data");
    ok &= expect(M11_Audio_RenderCsbAmigaEndaPcm(
                     endaSource, sizeof(endaSource), 0x44u, 0x4cu,
                     endaStereo, 32u, &endaFrames) && endaFrames == 17u,
                 "ENDA preserves its signed PCM cadence at device period 650");
    if (endaFrames == 17u) {
        ok &= expect(endaStereo[0] == -17.0f / 64.0f &&
                     endaStereo[1] == -19.0f / 64.0f &&
                     endaStereo[10] == 0.0f &&
                     endaStereo[18] == (127.0f / 128.0f) * (17.0f / 64.0f) &&
                     endaStereo[19] == (127.0f / 128.0f) * (19.0f / 64.0f),
                     "ENDA applies (volume+1)>>2 independently to L/R");
    }
    ok &= expect(!M11_Audio_RenderCsbAmigaEndaPcm(
                     endaSource, sizeof(endaSource), 0x44u, 0x4cu,
                     endaStereo, 16u, &endaFrames) && endaFrames == 0u,
                 "ENDA rejects a truncated stereo output buffer");
    ok &= expect(M11_Audio_PlayCsbAmigaEndaPcm(
                     &state, endaSource, sizeof(endaSource),
                     0x44u, 0x4cu, fnv1a((const unsigned char*)endaSource,
                                        (int)sizeof(endaSource))) &&
                 state.csbAmigaEndaSoundAccepted &&
                 state.csbAmigaEndaSoundByteCount == (int)sizeof(endaSource) &&
                 state.csbAmigaEndaSoundLeftVolume == 17 &&
                 state.csbAmigaEndaSoundRightVolume == 19 &&
                 state.csbAmigaEndaSoundDevicePeriod == 650,
                 "CSB ENDA transport retains separate Paula volumes and period");
    if (M11_Audio_IsAvailable(&state)) {
        ok &= expect(state.csbAmigaEndaStereoStream != NULL &&
                         state.csbAmigaEndaSoundQueuedCount == 1,
                     "CSB ENDA submits interleaved stereo to its own SDL stream");
    }
    ok &= expect(!M11_Audio_PlayCsbAmigaEndaPcm(
                     &state, endaSource, sizeof(endaSource),
                     0x44u, 0x4cu,
                     fnv1a((const unsigned char*)endaSource,
                           (int)sizeof(endaSource)) ^ 1u),
                 "ENDA rejects a mismatched authenticated source hash");
    M11_Audio_Shutdown(&state);
    ok &= test_exact_paula_period_ratio();
    ok &= test_enda_pal_period_ratio();
    ok &= test_two_runtime_pairs();
    ok &= test_enda_replaces_active_cue();
    return ok ? 0 : 1;
}
