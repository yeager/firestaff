#include "audio_sdl_m11.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>

#include <SDL3/SDL.h>

static int g_fail_next_open;

SDL_AudioStream *m11_test_open_audio_device_stream(
    SDL_AudioDeviceID device, const SDL_AudioSpec *spec,
    SDL_AudioStreamCallback callback, void *userdata)
{
    if (g_fail_next_open) {
        g_fail_next_open = 0;
        return NULL;
    }
    return SDL_OpenAudioDeviceStream(device, spec, callback, userdata);
}

static unsigned int test_fnv1a(const unsigned char *bytes, size_t count)
{
    unsigned int h = 2166136261u;
    size_t i;
    for (i = 0; i < count; ++i) h = (h ^ bytes[i]) * 16777619u;
    return h;
}

static void test_csb_towns_swoosh_transport(void)
{
    const unsigned char pcm[] = {0, 127, 128, 255};
    M11_AudioState state;
    int queued;
    assert(M11_Audio_Init(&state));
    assert(state.sdlStream);
    assert(M11_Audio_SetVolumes(&state, 100, 0, 100, 100));
    queued = state.queuedSampleCount;
    assert(M11_Audio_PlayCsbFmtownsAnmPcm(&state, (const int8_t *)pcm,
        sizeof(pcm), 5500, 64, test_fnv1a(pcm, sizeof(pcm))));
    assert(state.queuedSampleCount == queued);
    assert(state.csbFmtownsAnmPcm.samples[0] == 0.5f);
    assert(M11_Audio_SetVolumes(&state, 0, 100, 100, 100));
    assert(SDL_GetAudioStreamGain((SDL_AudioStream *)state.sdlStream) == 0.0f);
    assert(M11_Audio_SetHostPaused(&state, 1));
    assert(SDL_AudioStreamDevicePaused((SDL_AudioStream *)state.sdlStream));
    assert(M11_Audio_SetHostPaused(&state, 0));
    assert(!SDL_AudioStreamDevicePaused((SDL_AudioStream *)state.sdlStream));
    assert(M11_Audio_SetVolumes(&state, 128, 128, 128, 128));
    assert(SDL_GetAudioStreamGain((SDL_AudioStream *)state.sdlStream) == 1.0f);
    assert(M11_Audio_PlayCsbFmtownsAnmPcm(&state, (const int8_t *)pcm,
        sizeof(pcm), 5500, 64, test_fnv1a(pcm, sizeof(pcm))));
    assert(state.queuedSampleCount > queued);
    {
        unsigned char synthetic[1000] = {0};
        unsigned int hash = test_fnv1a(synthetic, sizeof(synthetic));
        assert(M11_Audio_PlayAmigaDmaPalPcmAtPaulaVolume(
            &state, synthetic, sizeof(synthetic), 334, hash, 64));
        assert(state.csbAmigaRuntimePcm.sampleCount ==
               (1000 * M11_AUDIO_SAMPLE_RATE + 10619 - 1) / 10619);
    }
    M11_Audio_Shutdown(&state);
}

int main(void)
{
    SDL_AudioSpec owner_spec;
    SDL_AudioStream *owner_stream;
    M11_AudioState state;

    assert(SDL_InitSubSystem(SDL_INIT_AUDIO));
    owner_spec.format = SDL_AUDIO_F32;
    owner_spec.channels = 1;
    owner_spec.freq = 22050;
    owner_stream = SDL_OpenAudioDeviceStream(
        SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &owner_spec, NULL, NULL);
    assert(owner_stream);
    assert(SDL_ResumeAudioStreamDevice(owner_stream));

    g_fail_next_open = 1;
    assert(M11_Audio_Init(&state));
    assert(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO);
    assert(SDL_GetAudioStreamDevice(owner_stream) != 0u);
    assert(SDL_PutAudioStreamData(owner_stream, "\0\0\0\0", 4));

    M11_Audio_Shutdown(&state);
    assert(SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO);
    assert(SDL_GetAudioStreamDevice(owner_stream) != 0u);
    assert(SDL_PutAudioStreamData(owner_stream, "\0\0\0\0", 4));

    SDL_DestroyAudioStream(owner_stream);
    test_csb_towns_swoosh_transport();
    puts("PASS: M11 audio failure preserves a shared SDL audio owner");
    return 0;
}
