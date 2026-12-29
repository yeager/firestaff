/*
 * ambient_layer_m11 — runtime state for the optional ambient layer.
 *
 * The layer owns enabled/volume/context state, the resolved file path and
 * one looping SDL3 stream of its own. It never touches M11_AudioState, so
 * source music and effects keep their streams, gains and queues. Probing
 * mirrors the soundtrack selector: <dir>/<context>.wav.
 *
 * Every public function runs on the host thread. Only the stream callback
 * runs on SDL's audio thread. It reads the loop buffer, which stays
 * unchanged from before the stream opens until after it is destroyed.
 *
 * No ReDMCSB equivalent — Firestaff audio extra. Default state is
 * disabled, so V1 launches never touch this module.
 */

#include "ambient_layer_m11.h"

#ifndef FIRESTAFF_NO_SDL_AUDIO
#include "firestaff_audio_device.h"
#include <SDL3/SDL.h>
#ifndef FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM
#define FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM SDL_OpenAudioDeviceStream
#else
SDL_AudioStream *FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
    SDL_AudioDeviceID device, const SDL_AudioSpec *spec,
    SDL_AudioStreamCallback callback, void *userdata);
#endif
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define M11_AMBIENT_DIR_CAP   512
#define M11_AMBIENT_PATH_CAP  768
#define M11_AMBIENT_NAME_CAP   64
#define M11_AMBIENT_MAX_FILE_BYTES (64 * 1024 * 1024)

static const char* const g_context_names[M11_AMBIENT_CONTEXT_COUNT] = {
    "none",
    "underground",
    "combat",
    "quiet"
};

static const char* const g_context_labels[M11_AMBIENT_CONTEXT_COUNT] = {
    "None",
    "Underground",
    "Combat",
    "Quiet"
};

/* SDL_LoadWAV is the only decoder in the build. Do not list a format that
 * cannot play: it would hide a usable .wav for the same context. */
static const char* const g_extensions[] = {
    ".wav",
    NULL
};

static int  g_enabled = 0;
static int  g_volume = 40;
static int  g_context = M11_AMBIENT_CONTEXT_NONE;
static char g_dir[M11_AMBIENT_DIR_CAP] = "";
static char g_resolvedPath[M11_AMBIENT_PATH_CAP] = "";
static float g_hostGain = 1.0f;
static int  g_paused = 0;
/* Path of the current start attempt. A file that fails is not retried
 * every frame; a new path or an off/on change allows another attempt. */
static char g_attemptedPath[M11_AMBIENT_PATH_CAP] = "";
static int  g_restart = 0;

#ifndef FIRESTAFF_NO_SDL_AUDIO
static SDL_AudioStream* g_stream = NULL;
static Uint8* g_loopPcm = NULL;
static size_t g_loopBytes = 0;
static size_t g_loopCursor = 0;
static float g_appliedGain = -1.0f;
static int g_streamRunning = 0;

static void SDLCALL ambient_loop_callback(void* userdata,
                                          SDL_AudioStream* stream,
                                          int additionalAmount,
                                          int totalAmount) {
    (void)userdata;
    (void)totalAmount;
    while (additionalAmount > 0) {
        size_t chunk = g_loopBytes - g_loopCursor;
        if (chunk > (size_t)additionalAmount) chunk = (size_t)additionalAmount;
        if (!SDL_PutAudioStreamData(stream, g_loopPcm + g_loopCursor,
                                    (int)chunk)) return;
        g_loopCursor += chunk;
        if (g_loopCursor == g_loopBytes) g_loopCursor = 0;
        additionalAmount -= (int)chunk;
    }
}

static void stop_stream(void) {
    /* Destroying the stream waits for its callback before the PCM is freed. */
    if (g_stream) SDL_DestroyAudioStream(g_stream);
    g_stream = NULL;
    SDL_free(g_loopPcm);
    g_loopPcm = NULL;
    g_loopBytes = 0;
    g_loopCursor = 0;
    g_appliedGain = -1.0f;
    g_streamRunning = 0;
}

static void start_stream(const char* path) {
    const char* backend = getenv("FIRESTAFF_AUDIO_ENABLE_SDL");
    SDL_AudioSpec spec;
    SDL_PathInfo info;
    Uint32 bytes = 0;
    int frameBytes;

    /* Same opt-out as M11_Audio_Init. */
    if (backend && strcmp(backend, "0") == 0) return;
    if (!SDL_GetPathInfo(path, &info) || info.type != SDL_PATHTYPE_FILE ||
        info.size > M11_AMBIENT_MAX_FILE_BYTES) return;
    if (!SDL_LoadWAV(path, &spec, &g_loopPcm, &bytes)) {
        g_loopPcm = NULL;
        return;
    }
    frameBytes = SDL_AUDIO_FRAMESIZE(spec);
    if (frameBytes <= 0 || bytes < (Uint32)frameBytes) {
        stop_stream();
        return;
    }
    g_loopBytes = bytes - bytes % (Uint32)frameBytes;
    if (!Firestaff_AudioDevice_PreparePlayback()) {
        stop_stream();
        return;
    }
    /* The stream opens paused; tick applies the gain before resuming it. */
    g_stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
        Firestaff_AudioDevice_ResolvePlayback(), &spec,
        ambient_loop_callback, NULL);
    if (!g_stream) stop_stream();
}
#endif

static int clamp_int(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

static int file_exists(const char* path) {
    struct stat st;
    if (!path || path[0] == '\0') return 0;
    if (stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode) ? 1 : 0;
}

static void resolve_default_directory(char* out, int outSize) {
    const char* home;
    int n;
    if (!out || outSize <= 0) return;
    out[0] = '\0';
    home = getenv("HOME");
#ifdef _WIN32
    if (!home || home[0] == '\0') home = getenv("USERPROFILE");
#endif
    if (!home || home[0] == '\0') return;
    n = snprintf(out, (size_t)outSize, "%s/.firestaff/ambient", home);
    if (n <= 0 || n >= outSize) {
        out[0] = '\0';
    }
}

static void refresh_resolved_path(void) {
    const char* dir;
    char fallbackDir[M11_AMBIENT_DIR_CAP];
    char name[M11_AMBIENT_NAME_CAP];
    int ei;

    g_resolvedPath[0] = '\0';

    if (!g_enabled) return;
    if (g_context <= M11_AMBIENT_CONTEXT_NONE ||
        g_context >= M11_AMBIENT_CONTEXT_COUNT) {
        return;
    }
    dir = g_dir[0] ? g_dir : NULL;
    if (!dir) {
        resolve_default_directory(fallbackDir, (int)sizeof(fallbackDir));
        if (fallbackDir[0] == '\0') return;
        dir = fallbackDir;
    }
    if (!M11_Ambient_ResolveContextName(g_context, name, (int)sizeof(name))) {
        return;
    }
    /* Strip the trailing extension placeholder from name (ResolveContextName
       returns the bare filename without extension). */
    for (ei = 0; g_extensions[ei] != NULL; ++ei) {
        char candidate[M11_AMBIENT_PATH_CAP];
        int n = snprintf(candidate, sizeof(candidate), "%s/%s%s",
                         dir, name, g_extensions[ei]);
        if (n <= 0 || n >= (int)sizeof(candidate)) continue;
        if (file_exists(candidate)) {
            /* Copy into g_resolvedPath (may be smaller than candidate). */
            size_t need = (size_t)n + 1;
            if (need <= sizeof(g_resolvedPath)) {
                memcpy(g_resolvedPath, candidate, need);
            }
            return;
        }
    }
}

const char* M11_Ambient_GetContextLabel(int context) {
    if (context < 0 || context >= M11_AMBIENT_CONTEXT_COUNT) {
        return NULL;
    }
    return g_context_labels[context];
}

void M11_Ambient_SetEnabled(int enabled) {
    enabled = enabled ? 1 : 0;
    if (enabled == g_enabled) return;
    g_enabled = enabled;
    g_restart = 1;
    refresh_resolved_path();
}

int M11_Ambient_GetEnabled(void) {
    return g_enabled;
}

void M11_Ambient_SetVolume(int volumePercent) {
    g_volume = clamp_int(volumePercent, 0, 100);
}

int M11_Ambient_GetVolume(void) {
    return g_volume;
}

void M11_Ambient_SetContext(int context) {
    if (context < 0 || context >= M11_AMBIENT_CONTEXT_COUNT) {
        context = M11_AMBIENT_CONTEXT_NONE;
    }
    if (context == g_context) return;
    g_context = context;
    refresh_resolved_path();
}

int M11_Ambient_GetContext(void) {
    return g_context;
}

const char* M11_Ambient_GetActivePath(void) {
    return g_resolvedPath;
}

void M11_Ambient_SetDirectory(const char* dirPath) {
    if (!dirPath || dirPath[0] == '\0') {
        g_dir[0] = '\0';
    } else {
        size_t len = strlen(dirPath);
        if (len >= sizeof(g_dir)) len = sizeof(g_dir) - 1;
        memcpy(g_dir, dirPath, len);
        g_dir[len] = '\0';
    }
    refresh_resolved_path();
}

const char* M11_Ambient_GetDirectory(void) {
    return g_dir;
}

int M11_Ambient_ResolveContextName(int context, char* outName, int outSize) {
    if (!outName || outSize <= 0) return 0;
    outName[0] = '\0';
    if (context < 0 || context >= M11_AMBIENT_CONTEXT_COUNT) return 0;
    if (context == M11_AMBIENT_CONTEXT_NONE) return 0;
    {
        int n = snprintf(outName, (size_t)outSize, "%s", g_context_names[context]);
        if (n <= 0 || n >= outSize) {
            outName[0] = '\0';
            return 0;
        }
    }
    return 1;
}

void M11_Ambient_SetHostGain(float gain) {
    if (!(gain > 0.0f)) gain = 0.0f;
    if (gain > 1.0f) gain = 1.0f;
    g_hostGain = gain;
}

void M11_Ambient_SetPaused(int paused) {
    g_paused = paused ? 1 : 0;
}

void M11_Ambient_Stop(void) {
    M11_Ambient_SetContext(M11_AMBIENT_CONTEXT_NONE);
    M11_Ambient_Tick();
}

int M11_Ambient_IsPlaying(void) {
#ifndef FIRESTAFF_NO_SDL_AUDIO
    return g_stream && g_streamRunning;
#else
    return 0;
#endif
}

void M11_Ambient_Tick(void) {
#ifndef FIRESTAFF_NO_SDL_AUDIO
    float gain;
    if (g_restart || strcmp(g_attemptedPath, g_resolvedPath) != 0) {
        g_restart = 0;
        stop_stream();
        memcpy(g_attemptedPath, g_resolvedPath, sizeof(g_attemptedPath));
        if (g_resolvedPath[0]) start_stream(g_resolvedPath);
    }
    if (!g_stream) return;
    gain = g_hostGain * (float)g_volume / 100.0f;
    if (gain != g_appliedGain && SDL_SetAudioStreamGain(g_stream, gain))
        g_appliedGain = gain;
    if (g_streamRunning == g_paused) {
        if (g_paused) {
            if (SDL_PauseAudioStreamDevice(g_stream)) g_streamRunning = 0;
        } else if (SDL_ResumeAudioStreamDevice(g_stream)) {
            g_streamRunning = 1;
        }
    }
#endif
}
