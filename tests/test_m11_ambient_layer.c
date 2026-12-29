/* Ambient layer regression: a generated WAV on SDL's dummy audio driver.
 * The postmix callback observes the samples the device would play. */
#include "ambient_layer_m11.h"
#include "m11_game_view.h"

#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <SDL3/SDL.h>

static SDL_AudioStream *g_stream;
static int g_open_count;
static int g_fail_open;
static SDL_AtomicInt g_frames;
static SDL_AtomicInt g_peak; /* millionths */

static void SDLCALL observe(void *userdata, const SDL_AudioSpec *spec,
                            float *buffer, int bytes)
{
    int count = bytes / (int)sizeof(float), i, peak = 0;
    (void)userdata;
    for (i = 0; i < count; ++i) {
        int value = (int)(fabsf(buffer[i]) * 1000000.0f);
        if (value > peak) peak = value;
    }
    SDL_SetAtomicInt(&g_peak, peak);
    SDL_AddAtomicInt(&g_frames, count / spec->channels);
}

SDL_AudioStream *m11_test_open_audio_device_stream(
    SDL_AudioDeviceID device, const SDL_AudioSpec *spec,
    SDL_AudioStreamCallback callback, void *userdata)
{
    if (g_fail_open) return NULL;
    g_stream = SDL_OpenAudioDeviceStream(device, spec, callback, userdata);
    assert(g_stream);
    ++g_open_count;
    assert(SDL_SetAudioPostmixCallback(SDL_GetAudioStreamDevice(g_stream),
                                       observe, NULL));
    return g_stream;
}

/* Peak after the device has consumed `frames` more sample frames. The first
 * buffers may predate a gain change, so only the last one is reported. */
static float peak_after(int frames)
{
    const int target = SDL_GetAtomicInt(&g_frames) + frames;
    const Uint64 start = SDL_GetTicks();
    while (SDL_GetAtomicInt(&g_frames) < target) {
        assert(SDL_GetTicks() - start < 10000u);
        SDL_Delay(2);
    }
    return (float)SDL_GetAtomicInt(&g_peak) / 1000000.0f;
}

static void put16(FILE *f, unsigned v) { fputc(v & 255, f); fputc((v >> 8) & 255, f); }
static void put32(FILE *f, unsigned v) { put16(f, v & 65535u); put16(f, v >> 16); }

/* Constant level, so the loop has no zero crossings to hide a gap in. */
static void write_wav(const char *path, int frames, int level)
{
    FILE *f = fopen(path, "wb");
    int i;
    assert(f);
    fputs("RIFF", f); put32(f, 36u + (unsigned)frames * 2u); fputs("WAVEfmt ", f);
    put32(f, 16); put16(f, 1); put16(f, 1);
    put32(f, 22050); put32(f, 44100); put16(f, 2); put16(f, 16);
    fputs("data", f); put32(f, (unsigned)frames * 2u);
    for (i = 0; i < frames; ++i) put16(f, (unsigned)level);
    assert(fclose(f) == 0);
}

static void write_text(const char *path)
{
    FILE *f = fopen(path, "wb");
    assert(f);
    fputs("not audio", f);
    assert(fclose(f) == 0);
}

static int is_near(float a, float b) { return fabsf(a - b) < 0.01f; }

static void test_playback(const char *dir)
{
    char underground[1024], combat[1024], quiet_ogg[1024];
    int opened;
    snprintf(underground, sizeof(underground), "%s/underground.wav", dir);
    snprintf(combat, sizeof(combat), "%s/combat.wav", dir);
    snprintf(quiet_ogg, sizeof(quiet_ogg), "%s/quiet.ogg", dir);
    /* 50 ms: every measurement below spans several loop boundaries. */
    write_wav(underground, 1102, 16384);
    write_wav(combat, 1102, 8192);
    write_text(quiet_ogg);

    M11_Ambient_SetDirectory(dir);
    M11_Ambient_SetVolume(100);

    /* Default is off: context alone must not open a device. */
    assert(!M11_Ambient_GetEnabled());
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_UNDERGROUND);
    M11_Ambient_Tick();
    assert(g_open_count == 0 && !M11_Ambient_IsPlaying());

    M11_Ambient_SetEnabled(1);
    M11_Ambient_Tick();
    assert(M11_Ambient_IsPlaying() && g_open_count == 1);
    assert(is_near(peak_after(22050), 0.5f));

    /* Live volume and master gain on the same stream. */
    M11_Ambient_SetVolume(50);
    M11_Ambient_Tick();
    assert(is_near(peak_after(11025), 0.25f));
    M11_Ambient_SetHostGain(0.5f);
    M11_Ambient_Tick();
    assert(is_near(peak_after(11025), 0.125f));
    M11_Ambient_SetVolume(0);
    M11_Ambient_Tick();
    assert(peak_after(11025) == 0.0f);
    M11_Ambient_SetVolume(100);
    M11_Ambient_SetHostGain(1.0f);
    M11_Ambient_Tick();
    assert(is_near(peak_after(11025), 0.5f));
    assert(g_open_count == 1);

    M11_Ambient_SetPaused(1);
    M11_Ambient_Tick();
    assert(!M11_Ambient_IsPlaying());
    assert(SDL_AudioStreamDevicePaused(g_stream));
    M11_Ambient_SetPaused(0);
    M11_Ambient_Tick();
    assert(M11_Ambient_IsPlaying() && g_open_count == 1);

    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_COMBAT);
    M11_Ambient_Tick();
    assert(g_open_count == 2);
    assert(is_near(peak_after(11025), 0.25f));

    /* Unsupported format, off, and leaving the dungeon are all silent. */
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_QUIET);
    M11_Ambient_Tick();
    assert(!M11_Ambient_IsPlaying() && M11_Ambient_GetActivePath()[0] == '\0');
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_COMBAT);
    M11_Ambient_Tick();
    assert(M11_Ambient_IsPlaying());
    M11_Ambient_SetEnabled(0);
    M11_Ambient_Tick();
    assert(!M11_Ambient_IsPlaying());
    opened = SDL_GetAtomicInt(&g_frames);
    SDL_Delay(200);
    assert(SDL_GetAtomicInt(&g_frames) == opened);
    M11_Ambient_SetEnabled(1);
    M11_Ambient_Tick();
    assert(M11_Ambient_IsPlaying());
    M11_Ambient_Stop();
    assert(!M11_Ambient_IsPlaying());
    assert(M11_Ambient_GetContext() == M11_AMBIENT_CONTEXT_NONE);

    /* A corrupt WAV is tried once and stays silent. */
    write_text(combat);
    opened = g_open_count;
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_COMBAT);
    M11_Ambient_Tick();
    M11_Ambient_Tick();
    assert(!M11_Ambient_IsPlaying() && g_open_count == opened);

    /* So is a device that will not open. */
    g_fail_open = 1;
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_UNDERGROUND);
    M11_Ambient_Tick();
    assert(!M11_Ambient_IsPlaying());
    g_fail_open = 0;
    M11_Ambient_SetEnabled(0);
    M11_Ambient_SetEnabled(1);
    M11_Ambient_Tick();
    assert(M11_Ambient_IsPlaying());

    /* Game-view shutdown, not the next frame, ends the loop. */
    {
        M11_GameViewState *view = calloc(1, sizeof(*view));
        assert(view);
        M11_GameView_Init(view);
        M11_GameView_Shutdown(view);
        free(view);
    }
    assert(!M11_Ambient_IsPlaying());

    remove(underground);
    remove(combat);
    remove(quiet_ogg);
}

static void test_context(void)
{
    M11_GameViewState *view = calloc(1, sizeof(*view));
    assert(view);
    assert(M11_GameView_GetAmbientContext(NULL) == M11_AMBIENT_CONTEXT_NONE);
    view->sourceKind = M11_GAME_SOURCE_BUILTIN_CATALOG;
    view->presentationMode = M12_PRESENTATION_V22_MODERN;
    view->world.gameTick = 5;
    view->world.lifecycle.lastCreatureAttackTime = (uint32_t)-200;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    view->active = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_UNDERGROUND);
    view->resting = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_QUIET);
    view->world.gameTick = 1000;
    view->world.lifecycle.lastCreatureAttackTime = 976;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_COMBAT);
    view->world.lifecycle.lastCreatureAttackTime = 975;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_QUIET);
    view->presentationMode = M12_PRESENTATION_V1_ORIGINAL;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    view->presentationMode = M12_PRESENTATION_V20_FILTERED;
    view->partyDead = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    view->partyDead = 0;

    view->sourceKind = M11_GAME_SOURCE_DM2_BOOT;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    view->resting = 0;
    view->dm2State.level_loaded = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_UNDERGROUND);
    view->dm2State.startup_menu_active = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);

    view->sourceKind = M11_GAME_SOURCE_CSB_BOOT;
    view->csbState.level_loaded = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_UNDERGROUND);
    view->csbState.startup_entrance_active = 1;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    view->sourceKind = M11_GAME_SOURCE_CSB_HINT_ORACLE;
    assert(M11_GameView_GetAmbientContext(view) == M11_AMBIENT_CONTEXT_NONE);
    free(view);
}

int main(int argc, char **argv)
{
    assert(argc == 2);
    assert(SDL_CreateDirectory(argv[1]));
    test_context();
    test_playback(argv[1]);
    puts("PASS: ambient layer loops, scales, switches and stops");
    SDL_Quit();
    return 0;
}
