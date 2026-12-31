#include "firestaff_amg_decode.h"
#include "csb_v1_fmtowns_anm.h"
#include "audio_sdl_m11.h"
#include "dm1_v1_iigs_audio.h"
#include "firestaff_audio_device.h"
#include "asset_find_by_hash.h"
#include "graphics_dat_snd3_loader_v1.h"
#include "song_dat_loader_v1.h"
#include "sound_event_snd3_map_v1.h"
#include "swsh_frontend_pc34_compat.h"
#include "csb_v1_audio_runtime_pc34_compat.h"
#include "dm1_v1_legacy_graphics_dat.h"
#include "dm1_v1_amiga_graphics_dat.h"
#include "dm1_v1_atari_st_graphics_dat.h"

#include <limits.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define M11_AUDIO_VOLUME_MIN 0
#define M11_AUDIO_VOLUME_MAX 128
#define M11_AUDIO_SOUND_PACK_PATH_CAPACITY 1024
#define M11_AUDIO_SOUND_PACK_MAX_SECONDS 10u
#define M11_AUDIO_TITLE_OVERRIDE_MAX_SECONDS 60u
#define M11_AUDIO_SOUND_PACK_MAX_BYTES (64u * 1024u * 1024u)
#define M11_AUDIO_CSB_SWSH_BYTES 9078
#define M11_AUDIO_CSB_SWSH_PERIOD 334
#define M11_AUDIO_DM1_ATARI_SWSH_MAX_SAMPLES \
    ((M11_AUDIO_SAMPLE_RATE * 20 * 20) / 1000)

/*
 * Guard: SDL3 headers are only included when we actually attempt real audio.
 * The build always links SDL3 via CMake, so this is safe.
 */
#ifdef FIRESTAFF_NO_SDL_AUDIO
#define M11_HAVE_SDL_AUDIO 0
#else
#include <SDL3/SDL.h>
#define M11_HAVE_SDL_AUDIO 1
#endif

#if M11_HAVE_SDL_AUDIO
#ifndef FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM
#define FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM SDL_OpenAudioDeviceStream
#else
SDL_AudioStream *FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
    SDL_AudioDeviceID device, const SDL_AudioSpec *spec,
    SDL_AudioStreamCallback callback, void *userdata);
#endif
#endif

#if M11_HAVE_SDL_AUDIO
/* ReDMCSB SOUND.C F0709 sends ADCMD_FINISH, WaitIOs both channels, then
 * starts the replacement sample (SOUND.C:397-420). SDL's push stream has no
 * matching command, so wait for the selected pair to drain before reusing it.
 * Keep a bound for removed/failed devices and never wait through host pause. */
static int m11_dm1_a36_wait_for_pair(M11_AudioState *state,
                                    SDL_AudioStream *stream)
{
    const Uint64 start = SDL_GetTicks();
    if (!state || !stream) return 0;
    /* A focus-paused stream cannot drain. Keep the new request queued so the
     * normal host-resume path can play it after focus returns. */
    if (state->hostPaused) return -1;
    if (SDL_AudioStreamDevicePaused(stream)) return 0;
    if (!SDL_FlushAudioStream(stream)) return 0;
    while (SDL_GetAudioStreamQueued(stream) > 0 ||
           SDL_GetAudioStreamAvailable(stream) > 0) {
        if (state->hostPaused) return -1;
        if (SDL_AudioStreamDevicePaused(stream)) return 0;
        if (SDL_GetTicks() - start >= 10000u) return 0;
        SDL_Delay(1u);
    }
    /* SDL's stream is drained once the device has pulled its last chunk, but
     * that chunk can still be in the device buffer. Wait one device period so
     * the prior pair is finished before matching F0709's WaitIO return. */
    {
        SDL_AudioSpec device_spec;
        int sample_frames = 0;
        SDL_AudioDeviceID device = SDL_GetAudioStreamDevice(stream);
        if (device && SDL_GetAudioDeviceFormat(device, &device_spec,
                                               &sample_frames) &&
            device_spec.freq > 0 && sample_frames > 0) {
            Uint64 delay_ms = ((Uint64)(unsigned int)sample_frames * 1000u +
                               (unsigned int)device_spec.freq - 1u) /
                              (unsigned int)device_spec.freq;
            SDL_Delay((Uint32)delay_ms);
        }
    }
    return 1;
}
#endif

/* ── helpers ─────────────────────────────────────────────────────── */

static int m11_clamp_volume(int value) {
    if (value < M11_AUDIO_VOLUME_MIN) return M11_AUDIO_VOLUME_MIN;
    if (value > M11_AUDIO_VOLUME_MAX) return M11_AUDIO_VOLUME_MAX;
    return value;
}

void M11_Audio_SetPreferredPlaybackDeviceName(const char* name) {
    Firestaff_AudioDevice_SetPreferredName(name);
}

static void m11_sound_free(M11_SoundBuffer* buf) {
    if (!buf) return;
    free(buf->samples);
    buf->samples = NULL;
    buf->sampleCount = 0;
    buf->capacity = 0;
}

static int m11_sound_reserve(M11_SoundBuffer* buf, int count) {
    float* next;
    if (!buf || count < 0) return 0;
    if (count <= buf->capacity) return 1;
    next = (float*)realloc(buf->samples, (size_t)count * sizeof(float));
    if (!next) return 0;
    buf->samples = next;
    buf->capacity = count;
    return 1;
}

static void m11_sound_clear(M11_SoundBuffer* buf) {
    if (!buf) return;
    buf->sampleCount = 0;
}

static int m11_sound_append_sample(M11_SoundBuffer* buf, float sample) {
    if (!buf || !m11_sound_reserve(buf, buf->sampleCount + 1)) return 0;
    buf->samples[buf->sampleCount++] = sample;
    return 1;
}

static unsigned int m11_fnv1a_bytes(const unsigned char* bytes, int count) {
    unsigned int hash = 2166136261u;
    int index;

    if (!bytes || count <= 0) return 0u;
    for (index = 0; index < count; ++index) {
        hash ^= bytes[index];
        hash *= 16777619u;
    }
    return hash ? hash : 1u;
}

/* The Atari ST SWSH sound is a PSG command stream, not PCM. Its waveform
 * is produced by a cycle-accurate YM2149
 * noise + envelope emulation from the original register values and
 * original VBlank waits.  Atari ST master clock = 2 MHz.
 *
 * YM2149 noise generator:  17-bit LFSR, XOR taps at bits 0 and 3.
 *   Clock rate = master_clock / (16 * NP), NP = max(1, reg6 & 0x1F).
 *
 * YM2149 envelope generator:
 *   Period = master_clock / (256 * EP), EP = reg0B | (reg0C << 8), min 1.
 *   Shape from reg 0D:
 *     0x09 = single decay  (15 -> 0, then hold 0)
 *     0x0D = decay-attack repeat (15 -> 0 -> 15, cycle)
 *
 * This path intentionally has no generic tone/noise fallback. */

#define YM2149_MASTER_CLOCK 2000000u

static int m11_render_dm1_swsh_psg_segment(M11_SoundBuffer* out,
                                            const unsigned char regs[14],
                                            unsigned int vblank_ms,
                                            unsigned int vblank_count,
                                            unsigned int* noise_lfsr,
                                            unsigned int* envelope_counter,
                                            unsigned int* envelope_pos) {
    unsigned int total_samples;
    unsigned int s;
    unsigned int noise_period;
    unsigned int lfsr;
    unsigned int env_ctr;
    unsigned int env_pos;
    unsigned int env_period;
    unsigned int env_shape;
    int noise_ch_a;
    int noise_ch_b;
    /* Fractional accumulators for sub-sample clocking (fixed-point 16.16) */
    unsigned int noise_frac = 0u;
    unsigned int noise_step;
    unsigned int env_frac = 0u;
    unsigned int env_step;

    if (!out || !regs || !noise_lfsr || !envelope_counter || !envelope_pos ||
        vblank_ms != 20u || vblank_count == 0u || vblank_count > 20u)
        return 0;
    total_samples = ((unsigned int)M11_AUDIO_SAMPLE_RATE * vblank_ms *
                     vblank_count) / 1000u;
    if (total_samples == 0u ||
        total_samples > (unsigned int)M11_AUDIO_DM1_ATARI_SWSH_MAX_SAMPLES ||
        !m11_sound_reserve(out, out->sampleCount + (int)total_samples))
        return 0;

    /* Noise period: NP = max(1, reg6 & 0x1F).
     * YM2149 clocks noise at master_clock / (16 * NP).
     * Fixed-point step per output sample = (master_clock / (16*NP)) / SR
     *   scaled to 16.16: (master_clock << 16) / (16 * NP * SR). */
    noise_period = (unsigned int)(regs[6] & 0x1fu);
    if (noise_period == 0u) noise_period = 1u;
    noise_step = (unsigned int)(((uint64_t)YM2149_MASTER_CLOCK << 16u) /
                                (16u * noise_period *
                                 (unsigned int)M11_AUDIO_SAMPLE_RATE));

    /* Envelope period: EP = reg0B | (reg0C << 8), min 1.
     * YM2149 clocks envelope at master_clock / (256 * EP).
     * One full envelope cycle = 32 steps (0..31) in the shape table. */
    env_period = (unsigned int)regs[11] | ((unsigned int)regs[12] << 8u);
    if (env_period == 0u) env_period = 1u;
    env_step = (unsigned int)(((uint64_t)YM2149_MASTER_CLOCK << 16u) /
                              (256u * env_period *
                               (unsigned int)M11_AUDIO_SAMPLE_RATE));

    env_shape = (unsigned int)regs[13] & 0x0fu;
    lfsr = *noise_lfsr ? *noise_lfsr : 0x1ffffu;
    env_ctr = *envelope_counter;
    env_pos = *envelope_pos;

    /* Mixer register 7: bits 3-5 = noise enable for channels A/B/C
     * (active low: 0 = enabled). */
    noise_ch_a = ((regs[7] & 0x08u) == 0u) ? 1 : 0;
    noise_ch_b = ((regs[7] & 0x10u) == 0u) ? 1 : 0;

    for (s = 0u; s < total_samples; ++s) {
        float amplitude;
        float noise_val;
        unsigned int env_level;

        /* Advance noise LFSR by fractional accumulator */
        noise_frac += noise_step;
        while (noise_frac >= 0x10000u) {
            unsigned int bit = (lfsr ^ (lfsr >> 3u)) & 1u;
            lfsr = (lfsr >> 1u) | (bit << 16u);
            noise_frac -= 0x10000u;
        }

        /* Advance envelope by fractional accumulator.
         * Each envelope "tick" advances env_pos by 1.
         * env_pos 0..31 = one full cycle. */
        env_frac += env_step;
        while (env_frac >= 0x10000u) {
            env_ctr++;
            env_frac -= 0x10000u;
        }

        /* Compute envelope level (0..15) from shape and position.
         * Shape 0x09: single decay  (15->0, hold 0)
         * Shape 0x0D: decay-attack repeat (15->0, 0->15, repeat) */
        env_pos = env_ctr / 16u;
        if (env_shape == 0x09u) {
            /* Single decay: 15..0 then hold 0 */
            if (env_pos > 15u)
                env_level = 0u;
            else
                env_level = 15u - env_pos;
        } else if (env_shape == 0x0Du) {
            /* Decay-attack repeat: period = 32 steps */
            unsigned int phase = env_pos % 32u;
            if (phase < 16u)
                env_level = 15u - phase;  /* decay */
            else
                env_level = phase - 16u;  /* attack */
        } else {
            /* Fallback: single decay (safe default) */
            if (env_pos > 15u)
                env_level = 0u;
            else
                env_level = 15u - env_pos;
        }

        /* Channel amplitude: if bit 4 of reg 8/9 is set, use envelope.
         * Otherwise use the fixed 4-bit level. Mix channels A+B. */
        amplitude = 0.0f;
        if (noise_ch_a) {
            float ch_a = (regs[8] & 0x10u)
                ? (float)env_level / 15.0f
                : (float)(regs[8] & 0x0fu) / 15.0f;
            amplitude += ch_a;
        }
        if (noise_ch_b) {
            float ch_b = (regs[9] & 0x10u)
                ? (float)env_level / 15.0f
                : (float)(regs[9] & 0x0fu) / 15.0f;
            amplitude += ch_b;
        }

        noise_val = (lfsr & 1u) ? 1.0f : -1.0f;
        if (!m11_sound_append_sample(out, noise_val * amplitude * 0.18f))
            return 0;
    }
    *noise_lfsr = lfsr;
    *envelope_counter = env_ctr;
    *envelope_pos = env_pos;
    return 1;
}

/*
 * Generate a sine-wave tone with exponential decay.
 *   freq_hz   — base frequency
 *   dur_ms    — duration in milliseconds
 *   amplitude — peak amplitude (0.0 .. 1.0)
 *   decay     — exponential decay rate (higher = faster fade)
 */
static void m11_gen_tone(M11_SoundBuffer* buf,
                         float freq_hz,
                         int dur_ms,
                         float amplitude,
                         float decay) {
    int count;
    int i;
    if (!buf) return;
    count = (M11_AUDIO_SAMPLE_RATE * dur_ms) / 1000;
    if (count > M11_AUDIO_MAX_SAMPLES) count = M11_AUDIO_MAX_SAMPLES;
    if (!m11_sound_reserve(buf, count)) return;
    buf->sampleCount = count;
    for (i = 0; i < count; ++i) {
        float t = (float)i / (float)M11_AUDIO_SAMPLE_RATE;
        float env = amplitude * expf(-decay * t);
        buf->samples[i] = env * sinf(2.0f * (float)M_PI * freq_hz * t);
    }
}

/*
 * Generate a noise burst with exponential decay (for percussive sounds).
 */
static void m11_gen_noise(M11_SoundBuffer* buf,
                          int dur_ms,
                          float amplitude,
                          float decay) {
    int count;
    int i;
    unsigned int seed = 0xDEAD;
    if (!buf) return;
    count = (M11_AUDIO_SAMPLE_RATE * dur_ms) / 1000;
    if (count > M11_AUDIO_MAX_SAMPLES) count = M11_AUDIO_MAX_SAMPLES;
    if (!m11_sound_reserve(buf, count)) return;
    buf->sampleCount = count;
    for (i = 0; i < count; ++i) {
        float t = (float)i / (float)M11_AUDIO_SAMPLE_RATE;
        float env = amplitude * expf(-decay * t);
        /* Simple LCG pseudo-random */
        seed = seed * 1103515245u + 12345u;
        float noise = ((float)(int)(seed >> 16) / 32768.0f) - 1.0f;
        buf->samples[i] = env * noise;
    }
}

/*
 * Mix: add src into dst (additive blend, clamped later by SDL).
 * If dst is shorter, extends it.
 */
static void m11_mix_into(M11_SoundBuffer* dst, const M11_SoundBuffer* src) {
    int i;
    if (!dst || !src) return;
    if (src->sampleCount <= 0) return;
    if (!m11_sound_reserve(dst, src->sampleCount)) return;
    if (src->sampleCount > dst->sampleCount)
        dst->sampleCount = src->sampleCount;
    for (i = 0; i < src->sampleCount; ++i) {
        dst->samples[i] += src->samples[i];
    }
}

/*
 * Pre-generate all marker sounds.  These are short procedural effects
 * designed to be recognizable placeholders for original DM1 sounds.
 */
static void m11_generate_sounds(M11_AudioState* state) {
    M11_SoundBuffer tmp;

    /* FOOTSTEP: low thud — 80 Hz sine + noise, 120 ms, fast decay */
    m11_sound_clear(&state->sounds[M11_AUDIO_MARKER_FOOTSTEP]);
    m11_gen_tone(&state->sounds[M11_AUDIO_MARKER_FOOTSTEP], 80.0f, 120, 0.5f, 12.0f);
    memset(&tmp, 0, sizeof(tmp));
    m11_gen_noise(&tmp, 60, 0.25f, 20.0f);
    m11_mix_into(&state->sounds[M11_AUDIO_MARKER_FOOTSTEP], &tmp);

    /* DOOR: creak — 200 Hz + 150 Hz beating, 200 ms */
    m11_sound_clear(&state->sounds[M11_AUDIO_MARKER_DOOR]);
    m11_gen_tone(&state->sounds[M11_AUDIO_MARKER_DOOR], 200.0f, 200, 0.4f, 6.0f);
    m11_sound_clear(&tmp);
    m11_gen_tone(&tmp, 150.0f, 200, 0.3f, 6.0f);
    m11_mix_into(&state->sounds[M11_AUDIO_MARKER_DOOR], &tmp);

    /* COMBAT: sharp metallic hit — 400 Hz + noise, 80 ms, fast decay */
    m11_sound_clear(&state->sounds[M11_AUDIO_MARKER_COMBAT]);
    m11_gen_tone(&state->sounds[M11_AUDIO_MARKER_COMBAT], 400.0f, 80, 0.6f, 18.0f);
    m11_sound_clear(&tmp);
    m11_gen_noise(&tmp, 40, 0.4f, 25.0f);
    m11_mix_into(&state->sounds[M11_AUDIO_MARKER_COMBAT], &tmp);

    /* CREATURE: low growl — 100 Hz + modulated noise, 150 ms */
    m11_sound_clear(&state->sounds[M11_AUDIO_MARKER_CREATURE]);
    m11_gen_tone(&state->sounds[M11_AUDIO_MARKER_CREATURE], 100.0f, 150, 0.5f, 8.0f);
    m11_sound_clear(&tmp);
    m11_gen_noise(&tmp, 100, 0.3f, 10.0f);
    m11_mix_into(&state->sounds[M11_AUDIO_MARKER_CREATURE], &tmp);

    /* SPELL: shimmer — 800 Hz high sine, 250 ms, gentle decay */
    m11_sound_clear(&state->sounds[M11_AUDIO_MARKER_SPELL]);
    m11_gen_tone(&state->sounds[M11_AUDIO_MARKER_SPELL], 800.0f, 250, 0.35f, 4.0f);
    m11_sound_clear(&tmp);
    m11_gen_tone(&tmp, 1200.0f, 200, 0.2f, 5.0f);
    m11_mix_into(&state->sounds[M11_AUDIO_MARKER_SPELL], &tmp);
    m11_sound_free(&tmp);
}

static int m11_file_exists(const char* path) {
    FILE* f;
    if (!path || !*path) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static int m11_media_path_exists(const char* path) {
    uint8_t* bytes = NULL;
    size_t byteCount = 0u;
    int readable;

    if (!path || !path[0]) return 0;
    if (strstr(path, "::") == NULL) return m11_file_exists(path);
    /* Virtual archive members have no host filesystem entry.  Probe them
     * through the shared reader and immediately release its in-memory view;
     * this is a read-only admission check, never an extraction. */
    readable = asset_read_path_alloc(path, &bytes, &byteCount) && bytes;
    free(bytes);
    return readable;
}

/* A selected game-data root can itself be the retail ZIP, rather than an
 * unpacked directory.  Keep the archive opaque: callers receive a virtual
 * member path and the shared reader supplies only that member in RAM. */
static int m11_path_has_zip_suffix(const char* path) {
    const char* suffix;
    if (!path || strstr(path, "::") != NULL) return 0;
    suffix = strrchr(path, '.');
    if (!suffix) return 0;
    return (suffix[0] == '.' &&
            (suffix[1] == 'z' || suffix[1] == 'Z') &&
            (suffix[2] == 'i' || suffix[2] == 'I') &&
            (suffix[3] == 'p' || suffix[3] == 'P') && suffix[4] == '\0');
}

static unsigned int m11_read_le16(const unsigned char* p) {
    return ((unsigned int)p[0]) | ((unsigned int)p[1] << 8);
}

static unsigned int m11_read_le32(const unsigned char* p) {
    return ((unsigned int)p[0]) |
           ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) |
           ((unsigned int)p[3] << 24);
}

static int m11_path_join(char* out, size_t outBytes, const char* dir, const char* name) {
    int n;
    size_t dirLen;
    if (!out || outBytes == 0 || !dir || !*dir || !name || !*name) return 0;
    dirLen = strlen(dir);
    n = snprintf(out, outBytes, "%s%s%s", dir, (dirLen > 0 && dir[dirLen - 1] == '/') ? "" : "/", name);
    return (n > 0 && (size_t)n < outBytes) ? 1 : 0;
}

static int m11_try_sound_pack_name(char* out,
                                   size_t outBytes,
                                   const char* dir,
                                   const char* name) {
    if (!m11_path_join(out, outBytes, dir, name)) return 0;
    return m11_file_exists(out);
}

static int m11_find_sound_pack_file(char* out,
                                    size_t outBytes,
                                    const char* dir,
                                    const V1_SoundEventSnd3MapEntry* entry) {
    char name[256];
    int n;
    if (!out || outBytes == 0 || !dir || !entry) return 0;

    n = snprintf(name, sizeof(name), "%02d.wav", entry->soundIndex);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    n = snprintf(name, sizeof(name), "sound-%02d.wav", entry->soundIndex);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    n = snprintf(name, sizeof(name), "sound_%02d.wav", entry->soundIndex);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    n = snprintf(name, sizeof(name), "snd3-%03u.wav", entry->snd3ItemIndex);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    n = snprintf(name, sizeof(name), "SND3_%03u.wav", entry->snd3ItemIndex);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    n = snprintf(name, sizeof(name), "%s.wav", entry->macroName);
    if (n > 0 && (size_t)n < sizeof(name) && m11_try_sound_pack_name(out, outBytes, dir, name)) return 1;
    return 0;
}

static double m11_decode_wav_sample(const unsigned char* p,
                                    unsigned int audioFormat,
                                    unsigned int bitsPerSample) {
    if (audioFormat == 3 && bitsPerSample == 32) {
        float v;
        memcpy(&v, p, sizeof(v));
        if (v < -1.0f) v = -1.0f;
        if (v > 1.0f) v = 1.0f;
        return (double)v;
    }

    if (audioFormat != 1) return 0.0;
    switch (bitsPerSample) {
        case 8:
            return ((double)p[0] - 128.0) / 128.0;
        case 16: {
            int16_t v = (int16_t)m11_read_le16(p);
            return (double)v / 32768.0;
        }
        case 24: {
            int32_t v = (int32_t)((unsigned int)p[0] |
                                  ((unsigned int)p[1] << 8) |
                                  ((unsigned int)p[2] << 16));
            if (v & 0x00800000) v |= (int32_t)0xFF000000u;
            return (double)v / 8388608.0;
        }
        case 32: {
            int32_t v = (int32_t)m11_read_le32(p);
            return (double)v / 2147483648.0;
        }
        default:
            return 0.0;
    }
}

static double m11_decode_wav_frame(const unsigned char* data,
                                   unsigned int frameIndex,
                                   unsigned int channels,
                                   unsigned int bytesPerSample,
                                   unsigned int audioFormat,
                                   unsigned int bitsPerSample) {
    unsigned int ch;
    double mixed = 0.0;
    const unsigned char* frame = data + ((size_t)frameIndex * channels * bytesPerSample);
    for (ch = 0; ch < channels; ++ch) {
        mixed += m11_decode_wav_sample(frame + ((size_t)ch * bytesPerSample), audioFormat, bitsPerSample);
    }
    return mixed / (double)channels;
}

static int m11_load_wav_to_stream(M11_SoundBuffer* dst, const char* path,
                                  unsigned int maxSeconds) {
    FILE* f;
    long fileSize;
    unsigned char* bytes;
    unsigned int pos = 12;
    unsigned int fmtSeen = 0;
    unsigned int dataSeen = 0;
    unsigned int audioFormat = 0;
    unsigned int channels = 0;
    unsigned int sampleRate = 0;
    unsigned int bitsPerSample = 0;
    unsigned int blockAlign = 0;
    const unsigned char* data = NULL;
    unsigned int dataBytes = 0;
    unsigned int bytesPerSample;
    unsigned int frameCount;
    int outCount;
    int i;

    if (!dst || !path || !*path) return 0;
    f = fopen(path, "rb");
    if (!f) return 0;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return 0; }
    fileSize = ftell(f);
    if (fileSize < 44 || fileSize > (long)M11_AUDIO_SOUND_PACK_MAX_BYTES) { fclose(f); return 0; }
    if (fseek(f, 0, SEEK_SET) != 0) { fclose(f); return 0; }

    bytes = (unsigned char*)malloc((size_t)fileSize);
    if (!bytes) { fclose(f); return 0; }
    if (fread(bytes, 1, (size_t)fileSize, f) != (size_t)fileSize) {
        free(bytes);
        fclose(f);
        return 0;
    }
    fclose(f);

    if (memcmp(bytes, "RIFF", 4) != 0 || memcmp(bytes + 8, "WAVE", 4) != 0) {
        free(bytes);
        return 0;
    }

    while (pos + 8u <= (unsigned int)fileSize) {
        const unsigned char* chunk = bytes + pos;
        unsigned int chunkSize = m11_read_le32(chunk + 4);
        unsigned int payload = pos + 8u;
        if (chunkSize > (unsigned int)fileSize || payload > (unsigned int)fileSize - chunkSize) break;
        if (memcmp(chunk, "fmt ", 4) == 0 && chunkSize >= 16u) {
            audioFormat = m11_read_le16(bytes + payload);
            channels = m11_read_le16(bytes + payload + 2u);
            sampleRate = m11_read_le32(bytes + payload + 4u);
            blockAlign = m11_read_le16(bytes + payload + 12u);
            bitsPerSample = m11_read_le16(bytes + payload + 14u);
            fmtSeen = 1;
        } else if (memcmp(chunk, "data", 4) == 0) {
            data = bytes + payload;
            dataBytes = chunkSize;
            dataSeen = 1;
        }
        pos = payload + chunkSize + (chunkSize & 1u);
    }

    if (!fmtSeen || !dataSeen || !data ||
        (audioFormat != 1 && audioFormat != 3) ||
        (channels != 1u && channels != 2u) ||
        sampleRate < 8000u || sampleRate > 192000u ||
        (bitsPerSample != 8u && bitsPerSample != 16u && bitsPerSample != 24u && bitsPerSample != 32u)) {
        free(bytes);
        return 0;
    }
    if (audioFormat == 3 && bitsPerSample != 32u) {
        free(bytes);
        return 0;
    }
    bytesPerSample = bitsPerSample / 8u;
    if (blockAlign != channels * bytesPerSample || blockAlign == 0u) {
        free(bytes);
        return 0;
    }
    if (dataBytes % blockAlign != 0u) {
        /* Reject malformed pack files that end mid-frame instead of silently
         * truncating the trailing partial sample pair/channel set. */
        free(bytes);
        return 0;
    }
    frameCount = dataBytes / blockAlign;
    if (frameCount == 0u || frameCount > sampleRate * maxSeconds) {
        free(bytes);
        return 0;
    }

    outCount = (int)(((unsigned long long)frameCount * M11_AUDIO_SAMPLE_RATE + sampleRate - 1u) / sampleRate);
    if (outCount <= 0 || !m11_sound_reserve(dst, outCount)) {
        free(bytes);
        return 0;
    }
    for (i = 0; i < outCount; ++i) {
        double sourcePos = ((double)i * (double)sampleRate) / (double)M11_AUDIO_SAMPLE_RATE;
        unsigned int base = (unsigned int)sourcePos;
        double frac = sourcePos - (double)base;
        unsigned int next = base + 1u;
        double a;
        double b;
        if (base >= frameCount) base = frameCount - 1u;
        if (next >= frameCount) next = frameCount - 1u;
        a = m11_decode_wav_frame(data, base, channels, bytesPerSample, audioFormat, bitsPerSample);
        b = m11_decode_wav_frame(data, next, channels, bytesPerSample, audioFormat, bitsPerSample);
        dst->samples[i] = (float)(a + (b - a) * frac);
    }
    dst->sampleCount = outCount;
    free(bytes);
    return 1;
}

static int m11_sdl_audio_backend_enabled(void) {
    const char* value = getenv("FIRESTAFF_AUDIO_ENABLE_SDL");
    if (!value || value[0] == '\0') {
        /* Sound is a normal game feature.  The original-data decoders already
         * fail closed at their source boundaries, so the absence of this
         * optional switch must not silently make every shipped game mute.
         * Keep an explicit opt-out for headless runs and diagnostics. */
        return 1;
    }
    if (value[0] == '0' && value[1] == '\0') {
        return 0;
    }
    return 1;
}

#if M11_HAVE_SDL_AUDIO
/* SDL3 applies a stream gain to every queued sample.  Keep the master gain at
 * that device boundary, then apply the music/SFX/UI gain while samples are
 * queued.  A single shared stream previously meant that M12's music slider
 * was recorded but had no audible effect.  This is transport-only: the
 * source sample bytes, rate, ordering and cadence remain unchanged. */
static int m11_sdl_queue_samples(M11_AudioState* state,
                                 const float* samples,
                                 int sample_count,
                                 int domain_volume) {
    float* scaled = NULL;
    float gain;
    int i;
    int queued;

    if (!state || !samples || sample_count <= 0 || !state->sdlStream) {
        return 0;
    }
    domain_volume = m11_clamp_volume(domain_volume);
    if (domain_volume == 0) {
        return 1;
    }
    gain = (float)domain_volume / (float)M11_AUDIO_VOLUME_MAX;
    if (gain == 1.0f) {
        queued = SDL_PutAudioStreamData((SDL_AudioStream*)state->sdlStream,
                                        samples,
                                        sample_count * (int)sizeof(float));
    } else {
        scaled = (float*)malloc((size_t)sample_count * sizeof(*scaled));
        if (!scaled) {
            return 0;
        }
        for (i = 0; i < sample_count; ++i) {
            scaled[i] = samples[i] * gain;
        }
        queued = SDL_PutAudioStreamData((SDL_AudioStream*)state->sdlStream,
                                        scaled,
                                        sample_count * (int)sizeof(float));
        free(scaled);
    }
    if (queued) {
        state->queuedSampleCount += sample_count;
    }
    return queued ? 1 : 0;
}
#endif

static const char* m11_find_song_dat_path(char* homeBuf, size_t homeBufBytes) {
    static const char kDm1Pc34SongDatMd5[] =
        "c20e5b8f756e360a631595cc9260f62d";
    const char* envPath = getenv("FIRESTAFF_SONG_DAT");
    const char* legacyEnvPath = getenv("SONG_DAT_PATH");
    const char* dm1DataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
    const char* dataRoot = getenv("FIRESTAFF_DATA");
    const char* home;
    if (m11_media_path_exists(envPath)) return envPath;
    if (m11_media_path_exists(legacyEnvPath)) return legacyEnvPath;
    if (m11_media_path_exists("SONG.DAT")) return "SONG.DAT";
    if (dm1DataDir && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/DATA/SONG.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
        if (m11_path_has_zip_suffix(dm1DataDir)) {
            n = snprintf(homeBuf, homeBufBytes, "%s::DATA/SONG.DAT", dm1DataDir);
            if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
        }
        n = snprintf(homeBuf, homeBufBytes, "%s/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA/SONG.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/fmtowns_iso/DATA/SONG.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
    }
    if (dataRoot && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/dm1/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA/SONG.DAT", dataRoot);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/dm1/fmtowns_iso/DATA/SONG.DAT", dataRoot);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
    }
    home = getenv("HOME");
    if (home && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/dm1/SONG.DAT", home);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/SONG.DAT", home);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/dm1-multilingual/SONG.DAT", home);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        /* Return an authenticated virtual ZIP member when no loose copy is
         * present. The shared reader loads only that member into RAM. */
        n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/dm1", home);
        if (n > 0 && (size_t)n < homeBufBytes &&
            asset_find_by_md5(homeBuf, kDm1Pc34SongDatMd5, homeBuf,
                              (int)homeBufBytes, 3)) return homeBuf;
    }
    return NULL;
}

static const char* m11_find_graphics_dat_path(char* homeBuf, size_t homeBufBytes) {
    static const char kDm1Pc34GraphicsDatMd5[] =
        "fa6b1aa29e191418713bf2cda93d962e";
    const char* envPath = getenv("FIRESTAFF_GRAPHICS_DAT");
    const char* dm1DataDir = getenv("FIRESTAFF_DM1_DATA_DIR");
    const char* dataRoot = getenv("FIRESTAFF_DATA");
    const char* home;
    if (m11_file_exists(envPath)) return envPath;
    if (m11_file_exists("GRAPHICS.DAT")) return "GRAPHICS.DAT";
    if (dm1DataDir && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/DATA/GRAPHICS.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
        if (m11_path_has_zip_suffix(dm1DataDir)) {
            n = snprintf(homeBuf, homeBufBytes, "%s::DATA/GRAPHICS.DAT", dm1DataDir);
            if (n > 0 && (size_t)n < homeBufBytes && m11_media_path_exists(homeBuf)) return homeBuf;
        }
        n = snprintf(homeBuf, homeBufBytes, "%s/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA/GRAPHICS.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/fmtowns_iso/DATA/GRAPHICS.DAT", dm1DataDir);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
    }
    if (dataRoot && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/dm1/dos_extract/Dungeon-Master_DOS_EN_Version-34/DATA/GRAPHICS.DAT", dataRoot);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/dm1/fmtowns_iso/DATA/GRAPHICS.DAT", dataRoot);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
    }
    home = getenv("HOME");
    if (home && homeBuf && homeBufBytes > 0) {
        int n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/dm1/GRAPHICS.DAT", home);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/GRAPHICS.DAT", home);
        if (n > 0 && (size_t)n < homeBufBytes && m11_file_exists(homeBuf)) return homeBuf;
        /* Keep original in-game SFX usable directly from a verified archive.
         * asset_read_path_alloc() reads this one virtual member into RAM. */
        n = snprintf(homeBuf, homeBufBytes, "%s/.firestaff/data/dm1", home);
        if (n > 0 && (size_t)n < homeBufBytes &&
            asset_find_by_md5(homeBuf, kDm1Pc34GraphicsDatMd5, homeBuf,
                              (int)homeBufBytes, 3)) return homeBuf;
    }
    return NULL;
}

static int m11_resample_snd3_to_stream(M11_SoundBuffer* dst,
                                       const V1_GraphicsSnd3Buffer* src) {
    int outCount;
    int i;
    if (!dst || !src || !src->samples || src->decodedSampleCount == 0) return 0;
    outCount = (int)(((long long)src->decodedSampleCount * M11_AUDIO_SAMPLE_RATE +
                      (M11_AUDIO_SOURCE_SND3_SAMPLE_RATE - 1)) /
                     M11_AUDIO_SOURCE_SND3_SAMPLE_RATE);
    if (outCount <= 0) return 0;
    if (!m11_sound_reserve(dst, outCount)) return 0;
    for (i = 0; i < outCount; ++i) {
        double sourcePos = ((double)i * (double)M11_AUDIO_SOURCE_SND3_SAMPLE_RATE) /
                           (double)M11_AUDIO_SAMPLE_RATE;
        int base = (int)sourcePos;
        double frac = sourcePos - (double)base;
        int next = base + 1;
        double a;
        double b;
        if (base < 0) base = 0;
        if (base >= (int)src->decodedSampleCount) base = (int)src->decodedSampleCount - 1;
        if (next >= (int)src->decodedSampleCount) next = (int)src->decodedSampleCount - 1;
        a = ((double)src->samples[base] - 128.0) / 128.0;
        b = ((double)src->samples[next] - 128.0) / 128.0;
        dst->samples[i] = (float)(a + (b - a) * frac);
    }
    dst->sampleCount = outCount;
    return 1;
}

static int m11_resample_snd8_to_stream(M11_SoundBuffer* dst,
                                       const V1_SndBuffer* src) {
    int outCount;
    int i;
    if (!dst || !src || !src->samples || src->decodedSampleCount == 0) return 0;
    outCount = (int)(((long long)src->decodedSampleCount * M11_AUDIO_SAMPLE_RATE +
                      (M11_AUDIO_SOURCE_SND8_SAMPLE_RATE - 1)) /
                     M11_AUDIO_SOURCE_SND8_SAMPLE_RATE);
    if (outCount <= 0) return 0;
    if (!m11_sound_reserve(dst, outCount)) return 0;
    for (i = 0; i < outCount; ++i) {
        double sourcePos = ((double)i * (double)M11_AUDIO_SOURCE_SND8_SAMPLE_RATE) /
                           (double)M11_AUDIO_SAMPLE_RATE;
        int base = (int)sourcePos;
        double frac = sourcePos - (double)base;
        int next = base + 1;
        double a;
        double b;
        if (base < 0) base = 0;
        if (base >= (int)src->decodedSampleCount) base = (int)src->decodedSampleCount - 1;
        if (next >= (int)src->decodedSampleCount) next = (int)src->decodedSampleCount - 1;
        a = (double)src->samples[base] / 128.0;
        b = (double)src->samples[next] / 128.0;
        dst->samples[i] = (float)(a + (b - a) * frac);
    }
    dst->sampleCount = outCount;
    return 1;
}

static int m11_sound_append(M11_SoundBuffer* dst, const M11_SoundBuffer* src) {
    int oldCount;
    int i;
    if (!dst || !src || src->sampleCount <= 0) return 0;
    oldCount = dst->sampleCount;
    if (!m11_sound_reserve(dst, oldCount + src->sampleCount)) return 0;
    for (i = 0; i < src->sampleCount; ++i) {
        dst->samples[oldCount + i] = src->samples[i];
    }
    dst->sampleCount = oldCount + src->sampleCount;
    return 1;
}

/* ReDMCSB MUSIC.C F0740:559-565 requests driver track zero (silence).
 * Stop only the native music owner: the sound-effect queue is independent. */
static int m11_stop_original_music(M11_AudioState* state) {
    int ok = 1;
    if (!state) return 0;
    state->titleMusicLoopActive = 0;
    state->titleMusicCursor = 0;
#if M11_HAVE_SDL_AUDIO
    if (state->musicStream) {
        if (!SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->musicStream)) ok = 0;
        if (!SDL_ClearAudioStream((SDL_AudioStream*)state->musicStream)) ok = 0;
    }
#endif
    state->hostResumeMusicStream = 0;
    return ok;
}

static void m11_clear_original_song(M11_AudioState* state) {
    if (!state) return;
    (void)m11_stop_original_music(state);
    m11_sound_free(&state->titleMusic);
    m11_sound_free(&state->titleMusicOverride);
    state->titleMusicOverrideActive = 0;
    state->originalSongAvailable = 0;
    state->originalSongDatPath[0] = '\0';
    state->originalSongPartCount = 0;
    state->originalSongSequenceWordCount = 0;
    state->originalSongPlayablePartCount = 0;
    state->originalSongLoopTargetPart = 0;
    state->originalSongLoopStartSample = 0;
}

static int m11_load_original_song_path(M11_AudioState* state,
                                       const char* path) {
    V1_SongManifest manifest;
    V1_SongSequence seq;
    V1_SndBuffer raw[V1_SONG_DAT_ITEM_COUNT];
    M11_SoundBuffer part[V1_SONG_DAT_ITEM_COUNT];
    char err[256];
    unsigned int i;
    int ok = 1;
    if (!state || !path || !path[0]) return 0;
    /* A startup receipt must never leave the earlier default SONG.DAT active
     * when the selected source has no compatible companion. */
    m11_clear_original_song(state);
    snprintf(state->originalSongDatPath, sizeof(state->originalSongDatPath),
             "%s", path);
    if (!V1_Song_ParseManifest(path, &manifest, err, sizeof(err))) {
        state->originalSongDatPath[0] = '\0';
        return 0;
    }
    if (!V1_Song_DecodeSequence(path, &manifest, &seq, err, sizeof(err)) ||
        !seq.hasEndMarker || seq.wordCount == 0) {
        state->originalSongDatPath[0] = '\0';
        return 0;
    }

    memset(raw, 0, sizeof(raw));
    memset(part, 0, sizeof(part));
    for (i = V1_SONG_DAT_FIRST_SND8_INDEX; i <= V1_SONG_DAT_LAST_SND8_INDEX; ++i) {
        if (!V1_Song_DecodeSnd8(path, &manifest, i, &raw[i], err, sizeof(err)) ||
            raw[i].sampleRateHz != M11_AUDIO_SOURCE_SND8_SAMPLE_RATE ||
            !m11_resample_snd8_to_stream(&part[i], &raw[i])) {
            ok = 0;
            break;
        }
        state->originalSongPartCount += 1;
    }

    if (ok) {
        m11_sound_clear(&state->titleMusic);
        for (i = 0; i < seq.wordCount; ++i) {
            unsigned int word = seq.words[i];
            unsigned int itemIndex = word & 0x7FFFu;
            if (word & 0x8000u) {
                unsigned int sequenceIndex;
                /* SELECTOR.C F8367:818-825: -1 restarts the score; other
                 * high-bit words jump to a zero-based sequence position. */
                unsigned int target = word == 0xFFFFu ? 0u : itemIndex;
                state->originalSongLoopTargetPart = (int)target;
                if (target >= i) { ok = 0; break; }
                for (sequenceIndex = 0; sequenceIndex < target; ++sequenceIndex)
                    state->originalSongLoopStartSample += part[seq.words[sequenceIndex]].sampleCount;
                break;
            }
            if (itemIndex < V1_SONG_DAT_FIRST_SND8_INDEX ||
                itemIndex > V1_SONG_DAT_LAST_SND8_INDEX ||
                !m11_sound_append(&state->titleMusic, &part[itemIndex])) {
                ok = 0;
                break;
            }
            state->originalSongPlayablePartCount += 1;
        }
        state->originalSongSequenceWordCount = (int)seq.wordCount;
    }

    for (i = V1_SONG_DAT_FIRST_SND8_INDEX; i <= V1_SONG_DAT_LAST_SND8_INDEX; ++i) {
        V1_Song_FreeSndBuffer(&raw[i]);
        m11_sound_free(&part[i]);
    }

    if (ok && state->titleMusic.sampleCount > 0 &&
        state->originalSongPartCount == V1_SONG_DAT_MUSIC_PART_COUNT &&
        state->originalSongLoopStartSample >= 0 &&
        state->originalSongLoopStartSample < state->titleMusic.sampleCount) {
        state->originalSongAvailable = 1;
    } else {
        m11_clear_original_song(state);
    }
    return state->originalSongAvailable;
}

static void m11_try_load_original_song(M11_AudioState* state) {
    char homePath[1024];
    const char* path;
    if (!state || getenv("FIRESTAFF_AUDIO_DISABLE_ORIGINAL_SONG")) return;
    path = m11_find_song_dat_path(homePath, sizeof(homePath));
    if (!path) return;
    (void)m11_load_original_song_path(state, path);
}

static int m11_load_original_snd3_path(M11_AudioState* state,
                                       const char* path) {
    V1_GraphicsSnd3Manifest manifest;
    char err[256];
    unsigned int i;
    if (!state || !path || !path[0] ||
        !V1_GraphicsSnd3_ParseManifest(path, &manifest, err, sizeof(err))) {
        return 0;
    }
    for (i = 0; i < M11_AUDIO_ORIGINAL_SOUND_COUNT; ++i) {
        m11_sound_free(&state->originalSounds[i]);
    }
    state->originalSnd3LoadedCount = 0;
    state->originalSnd3Available = 0;
    for (i = 0; i < V1_DM_SOUND_EVENT_COUNT && i < M11_AUDIO_ORIGINAL_SOUND_COUNT; ++i) {
        const V1_SoundEventSnd3MapEntry* entry = V1_SoundEventSnd3_Find((int)i);
        V1_GraphicsSnd3Buffer raw;
        if (!entry) continue;
        memset(&raw, 0, sizeof(raw));
        if (V1_GraphicsSnd3_DecodeItem(path, &manifest, entry->snd3ItemIndex,
                                      &raw, err, sizeof(err))) {
            if (raw.sampleRateHz == M11_AUDIO_SOURCE_SND3_SAMPLE_RATE &&
                m11_resample_snd3_to_stream(&state->originalSounds[i], &raw)) {
                state->originalSnd3LoadedCount += 1;
            }
            V1_GraphicsSnd3_FreeBuffer(&raw);
        }
    }
    state->originalSnd3Available = (state->originalSnd3LoadedCount == M11_AUDIO_ORIGINAL_SOUND_COUNT) ? 1 : 0;
    return state->originalSnd3LoadedCount > 0 ? 1 : 0;
}

static void m11_try_load_original_snd3(M11_AudioState* state) {
    char homePath[1024];
    const char* path;
    if (!state || getenv("FIRESTAFF_AUDIO_DISABLE_ORIGINAL_SND3")) return;
    path = m11_find_graphics_dat_path(homePath, sizeof(homePath));
    if (!path) return;
    (void)m11_load_original_snd3_path(state, path);
}

int M11_Audio_ApplySoundPackDir(M11_AudioState* state, const char* dir) {
    unsigned int i;
    if (!state || !state->initialized || !dir || !*dir) return 0;

    /* ReDMCSB DATA.C:1265 G0060 (I34E) assigns the 35 sound events to
     * GRAPHICS.DAT samples. A partial optional pack replaces only the
     * explicitly named event; it must preserve every other decoded SND3. */

    for (i = 0; i < V1_DM_SOUND_EVENT_COUNT && i < M11_AUDIO_ORIGINAL_SOUND_COUNT; ++i) {
        const V1_SoundEventSnd3MapEntry* entry = V1_SoundEventSnd3_Find((int)i);
        char path[M11_AUDIO_SOUND_PACK_PATH_CAPACITY];
        M11_SoundBuffer replacement;
        if (!entry || !m11_find_sound_pack_file(path, sizeof(path), dir, entry)) continue;
        memset(&replacement, 0, sizeof(replacement));
        if (m11_load_wav_to_stream(&replacement, path,
                                  M11_AUDIO_SOUND_PACK_MAX_SECONDS)) {
            m11_sound_free(&state->originalSounds[i]);
            state->originalSounds[i] = replacement;
            state->soundPackLoadedCount += 1;
        } else {
            m11_sound_free(&replacement);
        }
    }
    state->soundPackAvailable = state->soundPackLoadedCount > 0 ? 1 : 0;
    return state->soundPackLoadedCount;
}

static void m11_try_load_sound_pack(M11_AudioState* state) {
    if (getenv("FIRESTAFF_AUDIO_DISABLE_SOUND_PACK")) return;
    (void)M11_Audio_ApplySoundPackDir(state, getenv("FIRESTAFF_SOUND_PACK_DIR"));
}

#if M11_HAVE_SDL_AUDIO
/* SKULL.EXP's FM Towns CD_PLAY request sets AL's 0xc0 auto-repeat bits
 * (see dm2_v1_fmtowns_cd_dat.h). SDL streams do not repeat queued bytes.
 * Feed the retained, converted track only when the device requests more. */
static void SDLCALL m11_cdda_repeat_callback(void *userdata,
                                              SDL_AudioStream *stream,
                                              int additional_amount,
                                              int total_amount)
{
    M11_AudioState *state = (M11_AudioState *)userdata;
    (void)total_amount;
    if (!state || !state->cddaLoopPcm || !state->cddaLoopPcmSize) return;
    while (additional_amount > 0) {
        size_t chunk = state->cddaLoopPcmSize - state->cddaLoopCursor;
        if (chunk > (size_t)additional_amount) chunk = (size_t)additional_amount;
        if (chunk > (size_t)INT_MAX) chunk = (size_t)INT_MAX;
        if (!SDL_PutAudioStreamData(stream,
                                    state->cddaLoopPcm + state->cddaLoopCursor,
                                    (int)chunk))
            return;
        state->cddaLoopRefillCount++;
        state->cddaLoopCursor += chunk;
        if (state->cddaLoopCursor == state->cddaLoopPcmSize)
            state->cddaLoopCursor = 0;
        additional_amount -= (int)chunk;
    }
}
#endif

/* ── public API ──────────────────────────────────────────────────── */

#if M11_HAVE_SDL_AUDIO
/* SDL owns the callback's stream lock. The main thread takes the same lock
 * when changing oscillator ownership or reading a snapshot. No allocation,
 * source decoding or file access occurs on this callback. */
static void SDLCALL m11_iigs_doc_callback(void *userdata, SDL_AudioStream *stream,
    int additional_amount, int total_amount)
{
    M11_AudioState *state = (M11_AudioState *)userdata;
    float pcm[512U * 2U];
    size_t frames;
    (void)total_amount;
    if (!state || !state->iigsMixer || additional_amount <= 0) return;
    frames = ((size_t)additional_amount + sizeof(float)*2U-1U)/(sizeof(float)*2U);
    while (frames) {
        size_t chunk = frames > 512U ? 512U : frames;
        if (!dm1_v1_iigs_doc_mixer_render_f32_stereo(state->iigsMixer, pcm, chunk) ||
            !SDL_PutAudioStreamData(stream, pcm, (int)(chunk*2U*sizeof(float)))) return;
        frames -= chunk;
    }
}
#endif

int M11_Audio_InitDm1Iigs(M11_AudioState* state,
    const unsigned char* program, size_t programSize,
    const unsigned char* graphics, size_t graphicsSize)
{
    if (!state) return 0;
    memset(state, 0, sizeof(*state));
    state->iigsMixer = dm1_v1_iigs_doc_mixer_create(program, programSize,
        graphics, graphicsSize, 7159090U, 1U, 48000U);
    if (!state->iigsMixer) return 0;
    state->initialized = 1;
    state->masterVolume = state->sfxVolume = state->musicVolume =
        state->uiVolume = M11_AUDIO_VOLUME_MAX;
    state->cddaSourceVolume = 100;
    state->lastSoundIndex = state->lastMusicTrackId = -1;
#if M11_HAVE_SDL_AUDIO
    if (m11_sdl_audio_backend_enabled() && Firestaff_AudioDevice_PreparePlayback()) {
        SDL_AudioSpec spec;
        SDL_AudioStream* stream;
        spec.format = SDL_AUDIO_F32; spec.channels = 2; spec.freq = 48000;
        stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
            Firestaff_AudioDevice_ResolvePlayback(), &spec, m11_iigs_doc_callback, state);
        if (stream) {
            state->iigsStream = stream;
            if (SDL_ResumeAudioStreamDevice(stream)) state->backend = M11_AUDIO_BACKEND_SDL3;
            else { SDL_DestroyAudioStream(stream); state->iigsStream = NULL; }
        }
    }
#endif
    return 1;
}

int M11_Audio_PlayDm1IigsSound(M11_AudioState* state, unsigned soundIndex,
    unsigned char left, unsigned char right, unsigned masterLevel)
{
    DM1_V1_IigsSoundVolume volume;
    int accepted;
    if (!state || !state->initialized || !state->iigsMixer) return 0;
    volume.left = left; volume.right = right;
#if M11_HAVE_SDL_AUDIO
    if (state->iigsStream && !SDL_LockAudioStream(state->iigsStream)) return 0;
#endif
    accepted = dm1_v1_iigs_doc_mixer_trigger(state->iigsMixer, soundIndex, volume, masterLevel);
#if M11_HAVE_SDL_AUDIO
    if (state->iigsStream) SDL_UnlockAudioStream(state->iigsStream);
#endif
    if (accepted) state->lastSoundIndex = (int)soundIndex;
    return accepted;
}

int M11_Audio_GetDm1IigsSnapshot(M11_AudioState* state,
    struct DM1_V1_IigsDocSnapshot* out)
{
    int result;
    if (out) memset(out, 0, sizeof(*out));
    if (!state || !state->initialized || !state->iigsMixer || !out) return 0;
#if M11_HAVE_SDL_AUDIO
    if (state->iigsStream && !SDL_LockAudioStream(state->iigsStream)) return 0;
#endif
    result = dm1_v1_iigs_doc_mixer_snapshot(state->iigsMixer, out);
#if M11_HAVE_SDL_AUDIO
    if (state->iigsStream) SDL_UnlockAudioStream(state->iigsStream);
#endif
    return result;
}

int M11_Audio_Init(M11_AudioState* state) {
    if (!state) return 0;
    memset(state, 0, sizeof(*state));
    state->initialized = 1;
    state->masterVolume = M11_AUDIO_VOLUME_MAX;
    state->sfxVolume    = M11_AUDIO_VOLUME_MAX;
    state->musicVolume  = M11_AUDIO_VOLUME_MAX;
    state->uiVolume     = M11_AUDIO_VOLUME_MAX;
    state->titleMusicEnabled = 1;
    state->lastMarker   = M11_AUDIO_MARKER_NONE;
    state->lastSoundIndex = -1;
    state->lastMusicTrackId = -1;
    state->sdlStream    = NULL;
    state->cddaStream   = NULL;
    state->cddaPlaying  = 0;
    state->cddaPaused   = 0;
    state->cddaSourceVolume = 100;

    /* Pre-generate procedural sounds regardless of backend */
    m11_generate_sounds(state);
    /* Pass 54: opportunistically load SONG.DAT title music.  Source SND8
     * buffers are signed 8-bit mono at 11126 Hz; they are linearly resampled
     * once at init to the fixed 22050 Hz SDL float stream and concatenated
     * according to the SEQ2 words up to (not including) the bit-15 loop-back
     * marker. Explicit selector playback refills a bounded queue from this
     * buffer and jumps to the source sequence's recorded sample offset. */
    m11_try_load_original_song(state);

    /* Pass 53: opportunistically replace event-index playback with decoded
     * GRAPHICS.DAT SND3 buffers.  Source samples are unsigned 8-bit mono at
     * 6000 Hz; they are linearly resampled once at init to the fixed SDL
     * stream rate of 22050 Hz and queued as float mono.  A malformed source
     * item must not discard other authenticated items from the same bank:
     * each event decides from its own decoded buffer at playback time. */
    m11_try_load_original_snd3(state);

    /* Sound-pack support is source-index locked to the same ReDMCSB DM PC 3.4
     * sound-event namespace as the GRAPHICS.DAT SND3 path. Packs are opt-in
     * via FIRESTAFF_SOUND_PACK_DIR and may override any subset with .wav files
     * named by event index, SND3 item, or ReDMCSB macro. */
    m11_try_load_sound_pack(state);

#if M11_HAVE_SDL_AUDIO
    {
        SDL_AudioSpec spec;
        SDL_AudioStream* stream;

        /* Real playback is on by default. Source decoders still fail closed,
         * and a failed device initialization leaves the game running without
         * audio rather than replacing original data with generated audio.
         * Set FIRESTAFF_AUDIO_ENABLE_SDL=0 for headless diagnostics. */
        if (!m11_sdl_audio_backend_enabled()) {
            state->backend = M11_AUDIO_BACKEND_NONE;
            return 1;
        }

        if (!Firestaff_AudioDevice_PreparePlayback()) {
            fprintf(stderr, "firestaff: SDL audio initialization failed: %s\n",
                    SDL_GetError());
            state->backend = M11_AUDIO_BACKEND_NONE;
            return 1;
        }

        spec.format   = SDL_AUDIO_F32;
        spec.channels = 1;
        spec.freq     = M11_AUDIO_SAMPLE_RATE;

        stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
            Firestaff_AudioDevice_ResolvePlayback(),
            &spec,
            NULL,  /* no callback — we push data */
            NULL
        );

        if (!stream) {
            fprintf(stderr, "firestaff: SDL playback stream open failed: %s\n",
                    SDL_GetError());
            /* The SDL audio subsystem is process-shared. Another owner
             * (for example an intro or DM2 stream) may still be using it. A
             * failed attempt to add this stream must not tear that owner
             * down; SDL_Quit() handles the subsystem at process exit. */
            state->backend = M11_AUDIO_BACKEND_NONE;
            return 1;
        }

        if (!SDL_ResumeAudioStreamDevice(stream)) {
            fprintf(stderr, "firestaff: SDL playback stream resume failed: %s\n",
                    SDL_GetError());
            SDL_DestroyAudioStream(stream);
            state->backend = M11_AUDIO_BACKEND_NONE;
            return 1;
        }
        state->sdlStream = stream;
        state->backend   = M11_AUDIO_BACKEND_SDL3;

        /* CDDA stream: stereo 16-bit signed LE at 44100Hz for FM Towns */
        {
            SDL_AudioSpec cdda_spec;
            SDL_AudioStream *cdda;
            cdda_spec.format   = SDL_AUDIO_S16LE;
            cdda_spec.channels = 2;
            cdda_spec.freq     = 44100;
            cdda = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
                Firestaff_AudioDevice_ResolvePlayback(),
                &cdda_spec, m11_cdda_repeat_callback, state);
            if (cdda) {
                SDL_ResumeAudioStreamDevice(cdda);
                state->cddaStream = cdda;
            }
        }
    }
#else
    state->backend = M11_AUDIO_BACKEND_NONE;
#endif

    return 1;
}

void M11_Audio_Shutdown(M11_AudioState* state) {
    if (!state) return;

#if M11_HAVE_SDL_AUDIO
    for (int streamIndex = 0; streamIndex < 2; ++streamIndex) {
        if (state->dm1AmigaStereoStream[streamIndex]) {
            SDL_DestroyAudioStream(
                (SDL_AudioStream*)state->dm1AmigaStereoStream[streamIndex]);
            state->dm1AmigaStereoStream[streamIndex] = NULL;
        }
    }
    if (state->csbAmigaEndaStereoStream) {
        SDL_DestroyAudioStream(
            (SDL_AudioStream*)state->csbAmigaEndaStereoStream);
        state->csbAmigaEndaStereoStream = NULL;
    }
    for (int i = 0; i < 2; ++i) {
        if (state->csbAmigaRuntimeStereoStream[i]) {
            SDL_DestroyAudioStream(
                (SDL_AudioStream*)state->csbAmigaRuntimeStereoStream[i]);
            state->csbAmigaRuntimeStereoStream[i] = NULL;
        }
    }
    if (state->iigsStream) {
        SDL_DestroyAudioStream((SDL_AudioStream*)state->iigsStream);
        state->iigsStream = NULL;
    }
    if (state->movieStream) {
        SDL_DestroyAudioStream((SDL_AudioStream*)state->movieStream);
        state->movieStream = NULL;
    }
    if (state->musicStream) {
        SDL_DestroyAudioStream((SDL_AudioStream*)state->musicStream);
        state->musicStream = NULL;
    }
    if (state->cddaStream) {
        SDL_DestroyAudioStream((SDL_AudioStream*)state->cddaStream);
        state->cddaStream = NULL;
        free(state->cddaLoopPcm);
        state->cddaLoopPcm = NULL;
        state->cddaLoopPcmSize = 0;
        state->cddaLoopCursor = 0;
        state->cddaPlaying = 0;
        state->cddaPaused = 0;
    }
    if (state->sdlStream) {
        SDL_DestroyAudioStream((SDL_AudioStream*)state->sdlStream);
        state->sdlStream = NULL;
        /* Do NOT call SDL_QuitSubSystem(SDL_INIT_AUDIO) here.  Firestaff
         * runs several audio owners in sequence during a single launch:
         * the SWSH intro, the title-screen music, the M11 game view, and
         * DM2 module owners each Init/Shutdown their own audio state.
         * On macOS 26 CoreAudio, tearing the audio subsystem down and
         * bringing it up repeatedly races DestroyLogicalAudioDevice in
         * SDL_QuitAudio's hash-table iteration and segfaults there --
         * this is the crash in 3.0.307's shutdown path.  The individual
         * audio streams above are destroyed correctly; the subsystem
         * itself is cleaned up once by SDL_Quit() at process exit (see
         * firestaff_sdl_bridge.c:53).  This costs at most one idle
         * CoreAudio device reference for the rest of the process
         * lifetime, which is bounded and correct. */
    }
#endif

    dm1_v1_iigs_doc_mixer_destroy(state->iigsMixer);
    state->iigsMixer = NULL;
    state->hostResumeIigsStream = 0;
    state->hostResumeCsbAmigaEndaStereoStream = 0;
    memset(state->hostResumeCsbAmigaRuntimeStereoStream, 0,
           sizeof(state->hostResumeCsbAmigaRuntimeStereoStream));
    memset(state->hostResumeDm1AmigaStereoStream, 0,
           sizeof(state->hostResumeDm1AmigaStereoStream));
    state->csbAmigaEndaSoundAccepted = 0;
    state->csbAmigaEndaSoundByteCount = 0;
    state->csbAmigaEndaSoundLeftVolume = 0;
    state->csbAmigaEndaSoundRightVolume = 0;
    state->csbAmigaEndaSoundDevicePeriod = 0;
    state->csbAmigaEndaSoundHash = 0u;
    state->csbAmigaEndaSoundQueuedCount = 0;
    {
        int i;
        for (i = 0; i < M11_AUDIO_MARKER_COUNT; ++i) {
            m11_sound_free(&state->sounds[i]);
        }
        for (i = 0; i < M11_AUDIO_ORIGINAL_SOUND_COUNT; ++i) {
            m11_sound_free(&state->originalSounds[i]);
        }
        m11_sound_free(&state->titleMusic);
        m11_sound_free(&state->titleMusicOverride);
        m11_sound_free(&state->dm1AtariSwshProgram);
        m11_sound_free(&state->dm1Pc34SwshPcm);
        m11_sound_free(&state->csbSwshPcm);
        m11_sound_free(&state->csbAtariStPsg);
        m11_sound_free(&state->csbPc34RuntimePcm);
        m11_sound_free(&state->csbAmigaRuntimePcm);
        m11_sound_free(&state->csbFmtownsRuntimePcm);
        m11_sound_free(&state->csbFmtownsAnmPcm);
        m11_sound_free(&state->dm2FmtownsTitlePcm);
        m11_sound_free(&state->dm2MacSndPcm);
        m11_sound_free(&state->dm2MacMoviePcm);
    }

    state->hostPaused = 0;
    state->hostResumeSdlStream = 0;
    memset(state->hostResumeDm1AmigaStereoStream, 0,
           sizeof(state->hostResumeDm1AmigaStereoStream));
    state->hostResumeMusicStream = 0;
    state->hostResumeMovieStream = 0;
    state->hostResumeCddaStream = 0;
    state->initialized = 0;
    state->backend = M11_AUDIO_BACKEND_NONE;
    state->originalSnd3Available = 0;
    state->originalSnd3LoadedCount = 0;
    state->soundPackAvailable = 0;
    state->soundPackLoadedCount = 0;
    state->originalSongAvailable = 0;
    state->titleMusicOverrideActive = 0;
    state->originalSongPartCount = 0;
    state->originalSongSequenceWordCount = 0;
    state->originalSongPlayablePartCount = 0;
    state->lastMusicTrackId = -1;
    state->titleMusicLoopActive = 0;
    state->titleMusicCursor = 0;
    state->originalSongLoopTargetPart = 0;
    state->originalSongLoopStartSample = 0;
    state->titleMusicQueuedCount = 0;
    state->titleMusicPlayRequestCount = 0;
    state->titleMusicEnabled = 0;
    state->playedMarkerCount = 0;
    state->queuedSampleCount = 0;
    state->lastMarker = M11_AUDIO_MARKER_NONE;
    state->lastSoundIndex = -1;
    state->dm1AtariSwshProgramAccepted = 0;
    state->dm1AtariSwshRegisterWriteCount = 0;
    state->dm1AtariSwshWaitVblankCount = 0;
    state->dm1AtariSwshQueuedCount = 0;
    state->dm1Pc34SwshPcmAccepted = 0;
    state->dm1Pc34SwshPcmByteCount = 0;
    state->dm1Pc34SwshPcmSampleRateHz = 0;
    state->dm1Pc34SwshPcmHash = 0u;
    state->dm1Pc34SwshPcmQueuedCount = 0;
    state->csbSwshSourceAccepted = 0;
    state->csbSwshSourceByteCount = 0;
    state->csbSwshSourcePeriod = 0;
    state->csbSwshSourceHash = 0u;
    state->csbSwshQueuedCount = 0;
    state->csbAtariStSoundAccepted = 0;
    state->csbAtariStSoundQueuedCount = 0;
    state->csbAtariStSoundPeriod = 0;
    state->csbAtariStSoundHash = 0u;
    state->csbPc34RuntimeSoundAccepted = 0;
    state->csbPc34RuntimeSoundByteCount = 0;
    state->csbPc34RuntimeSoundTimerDivisor = 0;
    state->csbPc34RuntimeSoundHash = 0u;
    state->csbPc34RuntimeSoundQueuedCount = 0;
    state->csbAmigaRuntimeSoundAccepted = 0;
    state->csbAmigaRuntimeSoundByteCount = 0;
    state->csbAmigaRuntimeSoundPeriod = 0;
    state->csbAmigaRuntimeSoundSourceVolume = 0;
    state->csbAmigaRuntimeSoundHash = 0u;
    state->csbAmigaRuntimeSoundQueuedCount = 0;
    state->dm2FmtownsTitleSoundAccepted = 0;
    state->dm2FmtownsTitleSoundByteCount = 0;
    state->dm2FmtownsTitleSoundHash = 0u;
    state->dm2FmtownsTitleSoundPlayCount = 0;
    state->dm2FmtownsTitleSoundQueuedCount = 0;
    state->dm2MacSndAccepted = 0;
    state->dm2MacSndByteCount = 0;
    state->dm2MacSndRateHz = 0;
    state->dm2MacSndResourceId = -1;
    state->dm2MacSndHash = 0u;
    state->dm2MacSndPlayCount = 0;
    state->dm2MacSndQueuedCount = 0;
}

int M11_Audio_IsAvailable(const M11_AudioState* state) {
    if (!state || !state->initialized) return 0;
    return state->backend == M11_AUDIO_BACKEND_SDL3 ? 1 : 0;
}

int M11_Audio_SetVolumes(M11_AudioState* state,
                         int masterVolume,
                         int sfxVolume,
                         int musicVolume,
                         int uiVolume) {
    if (!state || !state->initialized) return 0;
    state->masterVolume = m11_clamp_volume(masterVolume);
    state->sfxVolume    = m11_clamp_volume(sfxVolume);
    state->musicVolume  = m11_clamp_volume(musicVolume);
    state->uiVolume     = m11_clamp_volume(uiVolume);

#if M11_HAVE_SDL_AUDIO
    if (state->iigsStream) {
        float gain = ((float)state->masterVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->sfxVolume / M11_AUDIO_VOLUME_MAX);
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->iigsStream, gain);
    }
    for (int streamIndex = 0; streamIndex < 2; ++streamIndex) {
        if (state->dm1AmigaStereoStream[streamIndex]) {
            float gain = (float)state->masterVolume / M11_AUDIO_VOLUME_MAX;
            SDL_SetAudioStreamGain(
                (SDL_AudioStream*)state->dm1AmigaStereoStream[streamIndex],
                gain);
        }
    }
    if (state->csbAmigaEndaStereoStream) {
        SDL_SetAudioStreamGain(
            (SDL_AudioStream*)state->csbAmigaEndaStereoStream,
            (float)state->masterVolume / M11_AUDIO_VOLUME_MAX);
    }
    for (int i = 0; i < 2; ++i) {
        if (state->csbAmigaRuntimeStereoStream[i])
            SDL_SetAudioStreamGain(
                (SDL_AudioStream*)state->csbAmigaRuntimeStereoStream[i],
                (float)state->masterVolume / M11_AUDIO_VOLUME_MAX);
    }
    if (state->sdlStream) {
        float gain = (float)state->masterVolume / (float)M11_AUDIO_VOLUME_MAX;
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->sdlStream,
                               gain);
    }
    if (state->musicStream) {
        float gain = ((float)state->masterVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->musicVolume / M11_AUDIO_VOLUME_MAX);
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->musicStream, gain);
    }
    if (state->movieStream)
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->movieStream,
            (float)state->masterVolume / (float)M11_AUDIO_VOLUME_MAX);
    if (state->cddaStream) {
        float gain = ((float)state->masterVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->musicVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->cddaSourceVolume / 100.0f);
        /* CDDA carries source PCM unchanged; apply user gain at playback so
         * queued music responds without discarding its position or pause. */
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->cddaStream, gain);
    }
#endif

    return 1;
}

int M11_Audio_SetCddaSourceVolume(M11_AudioState* state, int volume) {
    if (!state || !state->initialized) return 0;
    state->cddaSourceVolume = volume < 0 ? 0 : (volume > 100 ? 100 : volume);
#if M11_HAVE_SDL_AUDIO
    if (state->cddaStream) {
        float gain = ((float)state->masterVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->musicVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->cddaSourceVolume / 100.0f);
        SDL_SetAudioStreamGain((SDL_AudioStream*)state->cddaStream, gain);
    }
#endif
    return 1;
}

int M11_Audio_GetVolumes(const M11_AudioState* state,
                         int* outMaster,
                         int* outSfx,
                         int* outMusic,
                         int* outUi) {
    if (!state || !state->initialized ||
        !outMaster || !outSfx || !outMusic || !outUi) {
        return 0;
    }
    *outMaster = state->masterVolume;
    *outSfx    = state->sfxVolume;
    *outMusic  = state->musicVolume;
    *outUi     = state->uiVolume;
    return 1;
}

M11_AudioMarker M11_Audio_FallbackMarkerForSoundIndex(int soundIndex) {
    const V1_SoundEventSnd3MapEntry* entry = V1_SoundEventSnd3_Find(soundIndex);
    if (!entry) return M11_AUDIO_MARKER_NONE;

    /* Source-lock:
     * - ReDMCSB DEFS.H 100-127 defines the I34E 35-sound namespace.
     * - ReDMCSB TIMELINE.C 769/793/808 routes closing-door damage,
     *   creature-under-door thud, and door rattle through F0064.
     * - ReDMCSB GROUP.C 1807-1808 routes creature attack ordinals to
     *   G2003_aauc_CreatureSounds[][C0_ATTACK_SOUND]; GROUP.C 279-280
     *   routes creature movement via F0514_MOVE_GetSound.
     * - ReDMCSB PROJEXPL.C 587-600 routes projectile impact SFX.
     * The marker only selects the fallback procedural cue when original SND3
     * playback is unavailable; mapped source indices still prefer SND3 data. */
    if (soundIndex == 1 || soundIndex == 2 || soundIndex == 3) {
        return M11_AUDIO_MARKER_DOOR;
    }
    if ((soundIndex >= 19 && soundIndex <= 34) ||
        soundIndex == 17 || soundIndex == 18) {
        return M11_AUDIO_MARKER_CREATURE;
    }
    if (soundIndex == 5 || soundIndex == 6 || soundIndex == 14 ||
        soundIndex == 16) {
        return M11_AUDIO_MARKER_SPELL;
    }
    if (soundIndex == 8) {
        return M11_AUDIO_MARKER_CREATURE;
    }
    return M11_AUDIO_MARKER_COMBAT;
}

int M11_Audio_EmitMarker(M11_AudioState* state, M11_AudioMarker marker) {
    if (!state || !state->initialized) return 0;
    if (marker <= M11_AUDIO_MARKER_NONE || marker >= M11_AUDIO_MARKER_COUNT) return 0;

    state->lastMarker = marker;
    state->lastSoundIndex = -1;

    if (state->backend != M11_AUDIO_BACKEND_SDL3) {
        /* Fallback: record marker but don't play */
        return 0;
    }

#if M11_HAVE_SDL_AUDIO
    {
        const M11_SoundBuffer* snd = &state->sounds[marker];
        if (snd->sampleCount > 0 && state->sdlStream) {
            (void)m11_sdl_queue_samples(state, snd->samples,
                                        snd->sampleCount, state->sfxVolume);
        }
    }
#endif

    state->playedMarkerCount += 1;
    return 1;
}

int M11_Audio_EmitSoundIndex(M11_AudioState* state, int soundIndex, M11_AudioMarker fallbackMarker) {
    if (!state || !state->initialized) return 0;
    if (soundIndex < 0 || soundIndex >= M11_AUDIO_ORIGINAL_SOUND_COUNT) {
        return M11_Audio_EmitMarker(state, fallbackMarker);
    }

    state->lastSoundIndex = soundIndex;
    if (fallbackMarker > M11_AUDIO_MARKER_NONE && fallbackMarker < M11_AUDIO_MARKER_COUNT) {
        state->lastMarker = fallbackMarker;
    }

    /* A source sample is admissible per event, rather than only when the
     * complete 35-entry bank decoded.  Real PC34 GRAPHICS.DAT data can have
     * a single damaged or unavailable SND3 record; discarding every other
     * decoded source sample would wrongly replace it with a generated marker.
     * The buffer exists only after the source decoder (or an explicit pack)
     * accepted that exact event. */
    if (state->backend == M11_AUDIO_BACKEND_SDL3 &&
        state->originalSounds[soundIndex].sampleCount > 0) {
#if M11_HAVE_SDL_AUDIO
        const M11_SoundBuffer* snd = &state->originalSounds[soundIndex];
        if (state->sdlStream) {
            if (m11_sdl_queue_samples(state, snd->samples, snd->sampleCount,
                                      state->sfxVolume)) {
                state->playedMarkerCount += 1;
                return 1;
            }
        }
#endif
    }

    {
        int result = M11_Audio_EmitMarker(state, fallbackMarker);
        /* Preserve the source sound-event index even when playback has to fall
         * back to a marker/no-audio path.  Direct marker emissions still clear
         * lastSoundIndex in M11_Audio_EmitMarker(); this only applies to calls
         * that reached the event-index seam.  It gives headless probes a stable
         * ordering/identity breadcrumb without claiming original waveform or
         * cadence parity. */
        if (fallbackMarker > M11_AUDIO_MARKER_NONE && fallbackMarker < M11_AUDIO_MARKER_COUNT) {
            state->lastSoundIndex = soundIndex;
        }
        return result;
    }
}

int M11_Audio_EmitSourceSoundIndex(M11_AudioState* state, int soundIndex) {
    /* A DM1 event index names one authenticated SND3 entry.  Do not turn a
     * missing, malformed, or unavailable source sample into a generated
     * marker: that produces a plausible but wrong game sound.  Explicit host
     * UI marker calls retain their separate API; source-owned playback is
     * source-only and therefore silent on a source miss. */
    int emitted;
    if (!state || !state->initialized) {
        return 0;
    }
    if (soundIndex < 0 || soundIndex >= M11_AUDIO_ORIGINAL_SOUND_COUNT) {
        state->lastSoundIndex = -1;
        state->lastMarker = M11_AUDIO_MARKER_NONE;
        return 0;
    }
    emitted = M11_Audio_EmitSoundIndex(state, soundIndex,
                                       M11_AUDIO_MARKER_NONE);
    /* Source-owned playback does not emit a procedural marker.  Keep the
     * marker field as the last marker event; callers use it to distinguish
     * marker history from the independent source sound index. */
    return emitted;
}

int M11_Audio_PlayDm1Pc34SoundBlaster(M11_AudioState* state,
    const unsigned char* bank, size_t bankBytes, int soundIndex, int sourceVolume)
{
    V1_GraphicsSnd3View view;
    const V1_SoundEventSnd3MapEntry* entry = V1_SoundEventSnd3_Find(soundIndex);
    float* samples;
    size_t count = 0, capacity;
    int accepted = 1;
    if (!state || !state->initialized || !entry ||
        sourceVolume < -1 || sourceVolume > 3) return 0;
    if (state->soundPackAvailable) {
        /* An explicit partial pack owns the existing mixed cache: replaced
         * WAV events and its original fallback events must stay available.
         * These normalized host samples have no original byte-domain parity
         * claim. Apply the source gain without quantizing a user's WAV. */
        const M11_SoundBuffer* replacement = &state->originalSounds[soundIndex];
        float gain = 1.0f / (float)(1u << (3 - sourceVolume));
        if (!replacement->samples || replacement->sampleCount <= 0 ||
            replacement->sampleCount >
                (65535 * M11_AUDIO_SAMPLE_RATE + 5999) / 6000) return 0;
        count = (size_t)replacement->sampleCount;
        samples = (float*)malloc(count * sizeof(*samples));
        if (!samples) return 0;
        for (size_t i = 0; i < count; ++i)
            samples[i] = replacement->samples[i] * gain;
    } else {
        if (!V1_GraphicsSnd3_BorrowItemFromMemory(bank, bankBytes,
                entry->snd3ItemIndex, &view)) return 0;
        capacity = ((size_t)view.count * M11_AUDIO_SAMPLE_RATE + 5999) / 6000;
        samples = (float*)malloc(capacity * sizeof(*samples));
        if (!samples) return 0;
        if (!V1_GraphicsSnd3_RenderSoundBlasterPcm(&view, sourceVolume,
                samples, capacity, &count)) {
            free(samples);
            return 0;
        }
    }
    state->lastSoundIndex = soundIndex;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        /* ReDMCSB PC34 F8120 replaces the active sound: it overwrites the
         * current sample pointer/count even when playback is already active
         * (IBMIO.C:1989-1998). SDL's push stream otherwise appends, so clear
         * its pending PCM before accepting this replacement. Fail closed if
         * SDL cannot clear the old queue; never append a sound with unknown
         * prior stream contents. Other edition-specific streams stay separate. */
        if (SDL_ClearAudioStream((SDL_AudioStream*)state->sdlStream))
            accepted = m11_sdl_queue_samples(state, samples, (int)count,
                                              state->sfxVolume);
        else
            accepted = 0;
        if (accepted) ++state->playedMarkerCount;
    }
#endif
    /* SDL copies queued samples. The borrowed bank remains caller-owned;
     * neither source data nor its attenuation is cached to disk. */
    free(samples);
    return accepted;
}

static size_t m11_dm1_pc34_end_pcm_count(const unsigned char* source,
    size_t count, int signedPcm, unsigned divisor, unsigned volume) {
    if (!source || !count || count > 65535u ||
        (signedPcm != 0 && signedPcm != 1) || divisor != 238u || volume != 3u)
        return 0;
    return (size_t)(((uint64_t)count * divisor * M11_AUDIO_SAMPLE_RATE +
                     1193180u - 1u) / 1193180u);
}
int M11_Audio_RenderDm1Pc34EndPcm(const unsigned char* source, size_t count,
    int signedPcm, unsigned divisor, unsigned volume,
    float* samples, size_t capacity, size_t* outCount) {
    size_t outputCount = m11_dm1_pc34_end_pcm_count(
        source, count, signedPcm, divisor, volume);
    if (outCount) *outCount = 0;
    if (!outputCount || !samples || !outCount || capacity < outputCount) return 0;
    /* IBMIO.C F8120:1966 truncates 1193180/5000 to238. Sample i belongs
     * to floor(i*1193180/(238*host_rate)); do not first round its cadence. */
    for (size_t i = 0; i < outputCount; ++i) {
        size_t index = (size_t)(((uint64_t)i * 1193180u) /
                               ((uint64_t)divisor * M11_AUDIO_SAMPLE_RATE));
        if (index >= count) index = count - 1u;
        int value = signedPcm ? (source[index] < 128 ? source[index] :
                                (int)source[index] - 256) : (int)source[index] - 128;
        samples[i] = (float)value / 128.0f;
    }
    *outCount = outputCount;
    return 1;
}
void M11_Audio_StopDm1Pc34EndPcm(M11_AudioState* state) {
#if M11_HAVE_SDL_AUDIO
    if (state && state->initialized && state->backend == M11_AUDIO_BACKEND_SDL3 &&
        state->sdlStream) (void)SDL_ClearAudioStream((SDL_AudioStream*)state->sdlStream);
#else
    (void)state;
#endif
}
int M11_Audio_PlayDm1Pc34EndPcm(M11_AudioState* state,
    const unsigned char* source, size_t count, int signedPcm,
    unsigned divisor, unsigned volume, int* outQueued) {
    size_t capacity = m11_dm1_pc34_end_pcm_count(source, count, signedPcm, divisor, volume);
    size_t rendered = 0;
    float* samples;
    int accepted = 1;
    if (outQueued) *outQueued = 0;
    if (!state || !state->initialized || !capacity || !outQueued) return 0;
    if (state->backend == M11_AUDIO_BACKEND_NONE) return 1;
    if (state->backend != M11_AUDIO_BACKEND_SDL3 || !state->sdlStream) return 0;
    samples = malloc(capacity * sizeof(*samples));
    if (!samples) return 0;
    if (!M11_Audio_RenderDm1Pc34EndPcm(source, count, signedPcm, divisor,
            volume, samples, capacity, &rendered)) { free(samples); return 0; }
    /* F8120:1987-1997 replaces the current sample pointer/count. END owns
     * this SFX transport; consecutive SO commands do not append old voices. */
    M11_Audio_StopDm1Pc34EndPcm(state);
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        accepted = m11_sdl_queue_samples(state, samples, (int)rendered, state->sfxVolume);
        if (accepted && state->sfxVolume > 0) *outQueued = 1;
    }
#endif
    free(samples);
    return accepted;
}

int M11_Audio_SfxDrained(M11_AudioState* state) {
#if M11_HAVE_SDL_AUDIO
    if (state && state->initialized &&
        state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        SDL_AudioStream *stream = (SDL_AudioStream *)state->sdlStream;
        (void)SDL_FlushAudioStream(stream);
        return SDL_GetAudioStreamQueued(stream) <= 0 &&
               SDL_GetAudioStreamAvailable(stream) <= 0;
    }
#else
    (void)state;
#endif
    return 1;
}

int M11_Audio_PlayDm1AtariSwshDosoundProgram(M11_AudioState* state,
                                        const unsigned char* program,
                                        int programBytes,
                                        unsigned int vblankMs) {
    unsigned char regs[14] = {0};
    unsigned int pos = 0u;
    unsigned int writes = 0u;
    unsigned int waits = 0u;
    unsigned int lfsr = 0x1ffffu;
    unsigned int envelope_counter = 0u;
    unsigned int envelope_pos = 0u;

    if (!state || !state->initialized || !program || programBytes <= 0 ||
        vblankMs != 20u ||
        !SWSH_Compat_ValidateAtariDosoundProgram(program,
                                                 (unsigned int)programBytes)) {
        if (state) {
            m11_sound_clear(&state->dm1AtariSwshProgram);
            state->dm1AtariSwshProgramAccepted = 0;
            state->dm1AtariSwshRegisterWriteCount = 0;
            state->dm1AtariSwshWaitVblankCount = 0;
        }
        return 0;
    }
    m11_sound_clear(&state->dm1AtariSwshProgram);
    state->dm1AtariSwshProgramAccepted = 0;
    state->dm1AtariSwshRegisterWriteCount = 0;
    state->dm1AtariSwshWaitVblankCount = 0;
    while (pos + 1u < (unsigned int)programBytes) {
        const unsigned int reg = program[pos++];
        const unsigned int value = program[pos++];
        if (reg == 0xffu) {
            if (value == 0u) {
                if (pos != (unsigned int)programBytes || writes != 17u ||
                    waits != 20u || state->dm1AtariSwshProgram.sampleCount == 0) {
                    m11_sound_clear(&state->dm1AtariSwshProgram);
                    return 0;
                }
                state->dm1AtariSwshProgramAccepted = 1;
                state->dm1AtariSwshRegisterWriteCount = (int)writes;
                state->dm1AtariSwshWaitVblankCount = (int)waits;
#if M11_HAVE_SDL_AUDIO
                if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
                    if (m11_sdl_queue_samples(state,
                                              state->dm1AtariSwshProgram.samples,
                                              state->dm1AtariSwshProgram.sampleCount,
                                              state->sfxVolume)) {
                        ++state->dm1AtariSwshQueuedCount;
                    }
                }
#endif
                return 1;
            }
            if (value > 20u || waits > 20u - value ||
                !m11_render_dm1_swsh_psg_segment(&state->dm1AtariSwshProgram,
                                                  regs, vblankMs, value, &lfsr,
                                                  &envelope_counter,
                                                  &envelope_pos)) {
                m11_sound_clear(&state->dm1AtariSwshProgram);
                return 0;
            }
            waits += value;
            continue;
        }
        if (reg > 0x0du || writes >= 17u) {
            m11_sound_clear(&state->dm1AtariSwshProgram);
            return 0;
        }
        regs[reg] = (unsigned char)value;
        if (reg == 0x0du) {
            envelope_counter = 0u;
            envelope_pos = 0u;
        }
        ++writes;
    }
    m11_sound_clear(&state->dm1AtariSwshProgram);
    return 0;
}

int M11_Audio_PlayDm1Pc34SwshPcm(M11_AudioState* state,
                                 const unsigned char* source,
                                 int sourceBytes,
                                 unsigned int sourceRateHz,
                                 unsigned int sourceHash) {
    unsigned int outputCount;
    unsigned int outputIndex;

    if (!state || !state->initialized || !source ||
        sourceBytes != M11_AUDIO_DM1_PC34_SWSH_SAMPLE_BYTES ||
        sourceRateHz != M11_AUDIO_DM1_PC34_SWSH_SAMPLE_RATE ||
        sourceHash != SWSH_COMPAT_PC34_SWSHSND_FNV1A ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->dm1Pc34SwshPcm);
            state->dm1Pc34SwshPcmAccepted = 0;
            state->dm1Pc34SwshPcmByteCount = 0;
            state->dm1Pc34SwshPcmSampleRateHz = 0;
            state->dm1Pc34SwshPcmHash = 0u;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   sourceRateHz - 1u) / sourceRateHz;
    if (outputCount == 0u || outputCount > 65536u ||
        !m11_sound_reserve(&state->dm1Pc34SwshPcm, (int)outputCount)) {
        m11_sound_clear(&state->dm1Pc34SwshPcm);
        state->dm1Pc34SwshPcmAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            (outputIndex * sourceRateHz) / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes)
            sourceIndex = (unsigned int)sourceBytes - 1u;
        state->dm1Pc34SwshPcm.samples[outputIndex] =
            ((float)(int)source[sourceIndex] - 128.0f) / 128.0f;
    }
    state->dm1Pc34SwshPcm.sampleCount = (int)outputCount;
    state->dm1Pc34SwshPcmAccepted = 1;
    state->dm1Pc34SwshPcmByteCount = sourceBytes;
    state->dm1Pc34SwshPcmSampleRateHz = (int)sourceRateHz;
    state->dm1Pc34SwshPcmHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        if (m11_sdl_queue_samples(state, state->dm1Pc34SwshPcm.samples,
                                  state->dm1Pc34SwshPcm.sampleCount,
                                  state->sfxVolume)) {
            ++state->dm1Pc34SwshPcmQueuedCount;
        }
    }
#endif
    return 1;
}

int M11_Audio_PlayCsbSwshPcm(M11_AudioState* state,
                             const unsigned char* source,
                             int sourceBytes,
                             int sourcePeriod,
                             unsigned int sourceHash) {
    /* ReDMCSB SWSHSND.C F0908 assigns G0746/G0745/G0744 directly to the
     * two DMA channels.  PC34's 3.579545 MHz audio clock gives the source
     * rate 3579545/(2*period).  Resampling those signed 8-bit source bytes
     * to M11's mix rate is transport only: there is no marker, SND3, tone,
     * noise, or generated substitute on either rejection or success. */
    const unsigned int sourceRate =
        3579545u / (2u * (unsigned int)M11_AUDIO_CSB_SWSH_PERIOD);
    unsigned int outputCount;
    unsigned int outputIndex;

    if (!state || !state->initialized || !source ||
        sourceBytes != M11_AUDIO_CSB_SWSH_BYTES ||
        sourcePeriod != M11_AUDIO_CSB_SWSH_PERIOD || sourceHash == 0u ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash ||
        sourceRate == 0u) {
        if (state) {
            m11_sound_clear(&state->csbSwshPcm);
            state->csbSwshSourceAccepted = 0;
            state->csbSwshSourceByteCount = 0;
            state->csbSwshSourcePeriod = 0;
            state->csbSwshSourceHash = 0u;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   sourceRate - 1u) / sourceRate;
    if (outputCount == 0u || outputCount > 65536u ||
        !m11_sound_reserve(&state->csbSwshPcm, (int)outputCount)) {
        m11_sound_clear(&state->csbSwshPcm);
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            (outputIndex * sourceRate) / M11_AUDIO_SAMPLE_RATE;
        int signedSample;
        if (sourceIndex >= (unsigned int)sourceBytes) {
            sourceIndex = (unsigned int)sourceBytes - 1u;
        }
        signedSample = (int)(int8_t)source[sourceIndex];
        state->csbSwshPcm.samples[outputIndex] =
            (float)signedSample / 128.0f;
    }
    state->csbSwshPcm.sampleCount = (int)outputCount;
    state->csbSwshSourceAccepted = 1;
    state->csbSwshSourceByteCount = sourceBytes;
    state->csbSwshSourcePeriod = sourcePeriod;
    state->csbSwshSourceHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        if (m11_sdl_queue_samples(state, state->csbSwshPcm.samples,
                                  state->csbSwshPcm.sampleCount,
                                  state->sfxVolume)) {
            ++state->csbSwshQueuedCount;
        }
    }
#endif
    return 1;
}

int M11_Audio_Dm1AtariSoundIndex(int pc34Index)
{
    /* ReDMCSB DEFS.H:73-127, MEDIA019 versus MEDIA485. DATA.C:478
     * contains only 22 Atari effects: later movement/horn/cry samples are
     * absent. Entrance doors reuse C02 at a separately selected period. */
    static const signed char indices[35] = {
        0, 1, 2, 2, 4, 5, 20, 6, 8, 9, 10, 11, 12, 16, 17, 18,
        13, -1, -1, 14, 15, 19, 21, 3, -1, 7, -1, -1,
        -1, -1, -1, -1, -1, -1, -1
    };
    return pc34Index >= 0 && pc34Index < 35 ? indices[pc34Index] : -1;
}

int M11_Audio_EmitDm1AtariSound(M11_AudioState* state,
                               const char* graphicsPath, int pc34Index,
                               int sourceVolume)
{
    CsbV1AtariStSoundPayload payload = {0};
    int index = M11_Audio_Dm1AtariSoundIndex(pc34Index);
    int accepted;
    if (!state || index < 0 || !graphicsPath ||
        !csb_v1_audio_runtime_load_atari_st_sound_payload(
            graphicsPath, (int16_t)index, &payload)) return 0;
    /* SOUND.C F0060: Timer A period 145 for entrance, table period for
     * gameplay; zero volume selects the original soft PSG register table. */
    accepted = M11_Audio_PlayCsbAtariStPsgAtSourceVolume(state, payload.bytes,
        (int)payload.byteCount, pc34Index == 3 ? 145 : payload.spec.period,
        m11_fnv1a_bytes(payload.bytes, (int)payload.byteCount),
        sourceVolume > 1 ? 1 : 0);
    csb_v1_audio_runtime_atari_st_sound_payload_free(&payload);
    if (accepted) state->lastSoundIndex = pc34Index;
    return accepted;
}

int M11_Audio_EmitDm1AtariSoundResident(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index,
    int sourceVolume)
{
    DM1_V1_AtariStGraphicsDat dat;
    const CsbV1AtariStSoundSpec *spec;
    unsigned char *bytes;
    int index = M11_Audio_Dm1AtariSoundIndex(pc34Index);
    int count, accepted;
    if (!state || !graphics || index < 0 ||
        !dm1_v1_atari_st_graphics_open(graphics, graphicsSize, &dat)) return 0;
    spec = csb_v1_audio_runtime_atari_st_sound_spec((int16_t)index);
    if (!spec || spec->graphicIndex >= DM1_V1_ATARI_ST_GRAPHICS_COUNT ||
        dat.records[spec->graphicIndex].expanded_size < 2u) return 0;
    bytes = malloc(dat.records[spec->graphicIndex].expanded_size);
    if (!bytes) return 0;
    count = dm1_v1_atari_st_graphics_read(&dat, spec->graphicIndex, bytes,
        dat.records[spec->graphicIndex].expanded_size);
    if (count != dat.records[spec->graphicIndex].expanded_size) {
        free(bytes);
        return 0;
    }
    /* ReDMCSB SOUND.C F0060 (lines 860-915) consumes the resident graphic
     * pointer. Use the authenticated startup bytes; never reopen an archive
     * during an effect or substitute another sound when decoding rejects it. */
    accepted = M11_Audio_PlayCsbAtariStPsgAtSourceVolume(state, bytes, count,
        pc34Index == 3 ? 145 : spec->period,
        m11_fnv1a_bytes(bytes, count), sourceVolume > 1 ? 1 : 0);
    free(bytes);
    if (accepted) state->lastSoundIndex = pc34Index;
    return accepted;
}

int M11_Audio_EmitDm1AmigaSound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index)
{
    unsigned char* raw;
    size_t length = 0;
    int accepted = 0;
    /* DATA.C:1167-1200 MEDIA413, reordered by the engine's event IDs.
     * Keep this edition-owned: water elemental period is 138, not PC's 112.
     * SOUND.C:1435-1439 skips two header bytes and plays record length-2;
     * F0060:1102-1110 uses 72800/period and native Paula volumes. */
    static const struct { uint16_t graphic; uint8_t period; } sounds[35] = {
        {533,112},{534,112},{535,112},{535,145},{536,112},{537,112},
        {537,112},{539,112},{540,112},{541,112},{542,112},{543,112},
        {544,112},{546,112},{547,112},{549,138},{545,112},{569,138},
        {566,138},{552,112},{553,112},{554,112},{555,112},{550,112},
        {570,138},{551,112},{571,138},{572,112},{563,138},{564,138},
        {565,138},{567,138},{568,138},{573,138},{574,150}
    };
    if (!state || !graphics || pc34Index < 0 || pc34Index >= 35)
        return 0;
    raw = (unsigned char*)malloc(65535u);
    if (!raw) return 0;
    if (dm1_v1_legacy_graphics_read_raw(graphics, graphicsSize, 1,
            sounds[pc34Index].graphic, raw, 65535u, &length) && length > 2u) {
        accepted = M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(state,
            raw + 2u, (int)(length - 2u), sounds[pc34Index].period,
            m11_fnv1a_bytes(raw + 2u, (int)(length - 2u)), 64);
        if (accepted) state->lastSoundIndex = pc34Index;
    }
    free(raw);
    return accepted;
}

/* ReDMCSB DATA.C MEDIA719 binds A36 events to these native graphic rows and
 * periods. SOUND.C F0064/F0709 sends signed samples to paired audio.device
 * channels; MEMORY.C F0490's NOT_EXPANDED path supplies the source record. */
int M11_Audio_PlayDm1Amiga36Sound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int soundIndex,
    unsigned char leftVolume, unsigned char rightVolume)
{
    static const struct { uint16_t graphic; uint8_t period; } sounds[35] = {
        {671,112},{672,112},{673,112},{673,79},{674,112},{675,112},
        {675,112},{677,112},{678,112},{679,112},{680,112},{681,112},
        {682,112},{684,112},{685,112},{687,138},{683,112},{707,120},
        {704,86},{690,112},{691,112},{692,112},{693,112},{688,112},
        {708,138},{689,112},{709,138},{710,112},{701,138},{702,138},
        {703,138},{705,138},{706,138},{711,138},{712,150}
    };
    unsigned char* raw;
    size_t rawSize = 0u;
    unsigned int devicePeriod, sourceRate, outputCount, i;
    float* stereo = NULL;
    int accepted = 0;
    if (!state || !state->initialized || !graphics || soundIndex < 0 ||
        soundIndex >= 35 || leftVolume > 64u || rightVolume > 64u) return 0;
    raw = (unsigned char*)malloc(65535u);
    if (!raw) return 0;
    if (!dm1_v1_amiga36_graphic_read_raw(graphics, graphicsSize,
            sounds[soundIndex].graphic, raw, 65535u, &rawSize) ||
        rawSize <= 2u) goto done;
    devicePeriod = 72800u / sounds[soundIndex].period;
    if (!devicePeriod) goto done;
    sourceRate = 3579545u / devicePeriod;
    if (!sourceRate) goto done;
    outputCount = (unsigned int)(((rawSize - 2u) * M11_AUDIO_SAMPLE_RATE +
        sourceRate - 1u) / sourceRate);
    if (!outputCount || outputCount > 65536u) goto done;
    stereo = (float*)malloc((size_t)outputCount * 2u * sizeof(float));
    if (!stereo) goto done;
    for (i = 0u; i < outputCount; ++i) {
        unsigned int sourceIndex = i * sourceRate / M11_AUDIO_SAMPLE_RATE;
        float sample;
        if (sourceIndex >= (unsigned int)(rawSize - 2u))
            sourceIndex = (unsigned int)(rawSize - 3u);
        sample = (float)(int8_t)raw[2u + sourceIndex] / 128.0f;
        stereo[i * 2u] = sample * ((float)leftVolume / 64.0f) *
                         ((float)state->sfxVolume / M11_AUDIO_VOLUME_MAX);
        stereo[i * 2u + 1u] = sample * ((float)rightVolume / 64.0f) *
                              ((float)state->sfxVolume / M11_AUDIO_VOLUME_MAX);
    }
    accepted = 1;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 &&
        m11_sdl_audio_backend_enabled()) {
        int streamIndex = -1;
        int waitForPair = 0;
        for (int i = 0; i < 2; ++i) {
            SDL_AudioStream* candidate = (SDL_AudioStream*)
                state->dm1AmigaStereoStream[i];
            if (!candidate || (SDL_GetAudioStreamQueued(candidate) == 0 &&
                               SDL_GetAudioStreamAvailable(candidate) == 0)) {
                streamIndex = i;
                break;
            }
        }
        if (streamIndex < 0) {
            waitForPair = 1;
            int class0 = state->dm1AmigaStereoLeftVolume[0] +
                         state->dm1AmigaStereoRightVolume[0] > 25 ? 2 :
                         state->dm1AmigaStereoLeftVolume[0] +
                         state->dm1AmigaStereoRightVolume[0] < 15 ? 0 : 1;
            int class1 = state->dm1AmigaStereoLeftVolume[1] +
                         state->dm1AmigaStereoRightVolume[1] > 25 ? 2 :
                         state->dm1AmigaStereoLeftVolume[1] +
                         state->dm1AmigaStereoRightVolume[1] < 15 ? 0 : 1;
            streamIndex = class0 > class1 ? 1 : 0;
        }
        SDL_AudioStream* stream = (SDL_AudioStream*)
            state->dm1AmigaStereoStream[streamIndex];
        if (waitForPair) {
            int drained = m11_dm1_a36_wait_for_pair(state, stream);
            if (drained == 0) {
                accepted = 0;
                goto done;
            }
        }
        if (!stream) {
            SDL_AudioSpec spec;
            SDL_zero(spec);
            spec.format = SDL_AUDIO_F32;
            spec.channels = 2;
            spec.freq = M11_AUDIO_SAMPLE_RATE;
            stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
                Firestaff_AudioDevice_ResolvePlayback(), &spec, NULL, NULL);
            if (stream) {
                state->dm1AmigaStereoStream[streamIndex] = stream;
                (void)SDL_SetAudioStreamGain(stream,
                    (float)state->masterVolume / M11_AUDIO_VOLUME_MAX);
                if (state->hostPaused) {
                    state->hostResumeDm1AmigaStereoStream[streamIndex] = 1;
                } else if (!SDL_ResumeAudioStreamDevice(stream)) {
                    SDL_DestroyAudioStream(stream);
                    state->dm1AmigaStereoStream[streamIndex] = NULL;
                    stream = NULL;
                }
            }
        }
        if (stream && SDL_PutAudioStreamData(stream, stereo,
                (int)((size_t)outputCount * 2u * sizeof(float)))) {
            state->dm1AmigaStereoLeftVolume[streamIndex] = leftVolume;
            state->dm1AmigaStereoRightVolume[streamIndex] = rightVolume;
        }
    }
#endif
done:
    free(stereo);
    free(raw);
    if (accepted) state->lastSoundIndex = soundIndex;
    return accepted;
}

int M11_Audio_EmitDm1FmtownsSound(M11_AudioState* state,
    const unsigned char* graphics, size_t graphicsSize, int pc34Index,
    int sourceVolume)
{
    unsigned char* raw;
    size_t length = 0, samples;
    int accepted = 0;
    int index = M11_Audio_Dm1AtariSoundIndex(pc34Index);
    const CsbV1AtariStSoundSpec* spec =
        csb_v1_audio_runtime_atari_st_sound_spec((int16_t)index);
    /* DATA.C:1203-1227 MEDIA507/F20 has the same 22 record indices as
     * Atari. TOWNSIO.C:29-49 F20 reads unsigned PCM after a BE16 count;
     * F31 instead adds 0x80 to signed PCM before the same driver coding. */
    if (!state || !spec || !graphics || sourceVolume < 1 || sourceVolume > 127)
        return 0;
    raw = (unsigned char*)malloc(65535u);
    if (!raw) return 0;
    if (!dm1_v1_legacy_graphics_read_raw(graphics, graphicsSize, 0,
            spec->graphicIndex, raw, 65535u, &length) || length < 2u) goto done;
    samples = ((size_t)raw[0] << 8) | raw[1];
    if (samples > 31936u) samples = 31936u; /* Original PLAY_BUF limit. */
    if (!samples || samples > length - 2u) goto done;
    for (size_t i = 0; i < samples; ++i) raw[i] = raw[i + 2u] ^ 0x80u;
    accepted = M11_Audio_PlayCsbFmtownsRuntimePcm(state, (const int8_t*)raw,
        (int)samples, sourceVolume, m11_fnv1a_bytes(raw, (int)samples));
    if (accepted) state->lastSoundIndex = pc34Index;
done:
    free(raw);
    return accepted;
}

int M11_Audio_PlayCsbAtariStPsgAtSourceVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash, int sourceVolume) {
    CsbV1StSoundDecodeResult decoded;
    uint8_t* levels = NULL;
    size_t level_count;
    const uint64_t timer_hz = 614400u; /* MFP 2.4576 MHz / 4 */
    unsigned int output_count;
    unsigned int output_index;
    float previous_level = 0.0f;
    float previous_output = 0.0f;
    const float dc_decay = 1.0f - 6.2831853f * 20.0f / M11_AUDIO_SAMPLE_RATE;

    /* This receipt describes the current request, not a previous accepted
     * sound. Do not retain successful provenance when validation fails. */
    if (state) {
        state->csbAtariStSoundAccepted = 0;
        state->csbAtariStSoundPeriod = 0;
        state->csbAtariStSoundSourceVolume = 0;
        state->csbAtariStSoundHash = 0;
        m11_sound_clear(&state->csbAtariStPsg);
    }
    if (!state || !state->initialized || !source || sourceBytes < 3 ||
        sourcePeriod <= 10 || sourcePeriod > 255 || sourceHash == 0u ||
        (sourceVolume != 0 && sourceVolume != 1) ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash) {
        return 0;
    }
    level_count = ((size_t)source[0] << 8) | source[1];
    if (level_count == 0u || level_count > 65536u) {
        return 0;
    }
    levels = (uint8_t*)malloc(level_count);
    if (!levels) goto done;
    {
        int status = csb_v1_audio_runtime_decode_st_sound(
            source, (size_t)sourceBytes, 0u, levels, level_count, &decoded);
        /* Original CSB SND1 rows 1, 12 and 16 end one sample short.
         * F0061 reads beyond the record without a bound. Play only the
         * authenticated prefix; do not invent the unknown final sample. */
        if (status != 0 &&
            !(status == -2 && decoded.sampleCount + 1u == level_count &&
              decoded.encodedBytesConsumed == (size_t)sourceBytes)) goto done;
        if (status == 0 && decoded.sampleCount != level_count) goto done;
        level_count = decoded.sampleCount;
    }
    /* F0060 writes the period to the MFP Timer A data byte. Keep the
     * fractional rate until resampling so long samples retain their duration. */
    output_count = (unsigned int)(((uint64_t)level_count * M11_AUDIO_SAMPLE_RATE *
        (unsigned)sourcePeriod + timer_hz - 1u) / timer_hz);
    if (output_count == 0u || output_count > 262144u ||
        !m11_sound_reserve(&state->csbAtariStPsg, (int)output_count)) goto done;
    for (output_index = 0u; output_index < output_count; ++output_index) {
        size_t source_index = (size_t)((uint64_t)output_index * timer_hz /
            ((uint64_t)M11_AUDIO_SAMPLE_RATE * (unsigned)sourcePeriod));
        CsbV1PsgChannelAmplitudes amplitudes;
        float level, output;
        if (source_index >= level_count) source_index = level_count - 1u;
        amplitudes = sourceVolume
            ? csb_v1_audio_runtime_channel_amplitudes(
                  (int16_t)levels[source_index])
            : csb_v1_audio_runtime_channel_amplitudes_soft(
                  (int16_t)levels[source_index]);
        level = csb_v1_audio_runtime_ym2149_level(amplitudes);
        /* Approximate the ST's AC-coupled audio output with a 20 Hz
         * one-pole DC blocker. Preserve the register transitions. */
        output = level - previous_level + dc_decay * previous_output;
        previous_level = level;
        previous_output = output;
        state->csbAtariStPsg.samples[output_index] = output;
    }
    state->csbAtariStPsg.sampleCount = (int)output_count;
    state->csbAtariStSoundAccepted = 1;
    state->csbAtariStSoundPeriod = sourcePeriod;
    state->csbAtariStSoundSourceVolume = sourceVolume;
    state->csbAtariStSoundHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        /* ReDMCSB SOUND.C F0060 lines 888-930 replaces the Timer-A sample
         * pointer and remaining count for each Atari ST sound. The second
         * ANIMATE.SCR cue begins before the first has finished, so the host
         * stream must discard its old PSG tail before accepting the new cue. */
        if (SDL_ClearAudioStream((SDL_AudioStream*)state->sdlStream) &&
            m11_sdl_queue_samples(state, state->csbAtariStPsg.samples,
                                  state->csbAtariStPsg.sampleCount,
                                  state->sfxVolume)) {
            ++state->csbAtariStSoundQueuedCount;
        }
    }
#endif
    free(levels);
    return 1;
done:
    free(levels);
    m11_sound_clear(&state->csbAtariStPsg);
    return 0;
}

int M11_Audio_PlayCsbAtariStPsg(M11_AudioState* state,
                                const unsigned char* source,
                                int sourceBytes,
                                int sourcePeriod,
                                unsigned int sourceHash) {
    return M11_Audio_PlayCsbAtariStPsgAtSourceVolume(
        state, source, sourceBytes, sourcePeriod, sourceHash, 1);
}

int M11_Audio_PlayCsbPc34RuntimePcmAtSourceVolume(
    M11_AudioState* state,
    const unsigned char* source,
    int sourceBytes,
    int timerDivisor,
    unsigned int sourceHash,
    int sourceVolume) {
    const unsigned int pitHz = 1193180u;
    unsigned int sourceRate;
    unsigned int outputCount;
    unsigned int outputIndex;

    /* IBMIO.C F8119 computes its timer from 1193180 / P3304.  For the
     * PC3.4 SOUND_DATA rows, the 112/138/145/150 field is that divisor.
     * The bytes are original signed 8-bit PCM; host resampling is transport,
     * not a generated substitute for unavailable source material. */
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        timerDivisor <= 0 || sourceHash == 0u ||
        sourceVolume < 1 || sourceVolume > 3 ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->csbPc34RuntimePcm);
            state->csbPc34RuntimeSoundAccepted = 0;
        }
        return 0;
    }
    sourceRate = pitHz / (unsigned int)timerDivisor;
    if (sourceRate == 0u) {
        m11_sound_clear(&state->csbPc34RuntimePcm);
        state->csbPc34RuntimeSoundAccepted = 0;
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   sourceRate - 1u) / sourceRate;
    if (outputCount == 0u || outputCount > 65536u ||
        !m11_sound_reserve(&state->csbPc34RuntimePcm, (int)outputCount)) {
        m11_sound_clear(&state->csbPc34RuntimePcm);
        state->csbPc34RuntimeSoundAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            (outputIndex * sourceRate) / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes) {
            sourceIndex = (unsigned int)sourceBytes - 1u;
        }
        state->csbPc34RuntimePcm.samples[outputIndex] =
            (float)(int8_t)source[sourceIndex] / 128.0f;
    }
    state->csbPc34RuntimePcm.sampleCount = (int)outputCount;
    state->csbPc34RuntimeSoundAccepted = 1;
    state->csbPc34RuntimeSoundByteCount = sourceBytes;
    state->csbPc34RuntimeSoundTimerDivisor = timerDivisor;
    state->csbPc34RuntimeSoundSourceVolume = sourceVolume;
    state->csbPc34RuntimeSoundHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        int sourceScaledVolume =
            (state->sfxVolume * sourceVolume + 1) / 3;
        if (m11_sdl_queue_samples(state, state->csbPc34RuntimePcm.samples,
                                  state->csbPc34RuntimePcm.sampleCount,
                                  sourceScaledVolume)) {
            ++state->csbPc34RuntimeSoundQueuedCount;
        }
    }
#endif
    return 1;
}

int M11_Audio_PlayCsbPc34RuntimePcm(M11_AudioState* state,
                                    const unsigned char* source,
                                    int sourceBytes,
                                    int timerDivisor,
                                    unsigned int sourceHash) {
    return M11_Audio_PlayCsbPc34RuntimePcmAtSourceVolume(
        state, source, sourceBytes, timerDivisor, sourceHash, 3);
}

static int m11_play_amiga_runtime_pcm(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash, int sourceVolume,
    int volumeMinimum, int volumeMaximum, int directDevicePeriod,
    unsigned int amigaClockHz)
{
    const unsigned int sourcePeriodNumerator = 72800u;
    unsigned int devicePeriod;
    unsigned int sourceRate;
    unsigned int outputCount;
    unsigned int outputIndex;

    /* ReDMCSB SOUND.C F0709 lines 404-416 assigns the same signed source
     * bytes to left/right and calculates ioa_Period = 72800 / Period.
     * Paula consumes one signed byte per audio period. */
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        sourcePeriod <= 0 ||
        (!directDevicePeriod && sourcePeriod > (int)sourcePeriodNumerator) ||
        (directDevicePeriod && sourcePeriod > 65535) ||
        sourceHash == 0u || sourceVolume < volumeMinimum || sourceVolume > volumeMaximum ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->csbAmigaRuntimePcm);
            state->csbAmigaRuntimeSoundAccepted = 0;
        }
        return 0;
    }
    devicePeriod = directDevicePeriod
        ? (unsigned int)sourcePeriod
        : sourcePeriodNumerator / (unsigned int)sourcePeriod;
    if (devicePeriod == 0u) {
        m11_sound_clear(&state->csbAmigaRuntimePcm);
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    /* Commodore Hardware Reference Manual, Audio Hardware, table 5-4:
     * The supplied clock is the audio clock, not the CPU clock. Each
     * period consumes one byte sample; a DMA word contains two samples. */
    sourceRate = amigaClockHz / devicePeriod;
    if (sourceRate == 0u) {
        m11_sound_clear(&state->csbAmigaRuntimePcm);
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   sourceRate - 1u) / sourceRate;
    if (outputCount == 0u || outputCount > 65536u ||
        !m11_sound_reserve(&state->csbAmigaRuntimePcm, (int)outputCount)) {
        m11_sound_clear(&state->csbAmigaRuntimePcm);
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            (outputIndex * sourceRate) / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes) sourceIndex =
            (unsigned int)sourceBytes - 1u;
        state->csbAmigaRuntimePcm.samples[outputIndex] =
            (float)(int8_t)source[sourceIndex] / 128.0f;
    }
    state->csbAmigaRuntimePcm.sampleCount = (int)outputCount;
    state->csbAmigaRuntimeSoundAccepted = 1;
    state->csbAmigaRuntimeSoundByteCount = sourceBytes;
    state->csbAmigaRuntimeSoundPeriod = sourcePeriod;
    state->csbAmigaRuntimeSoundSourceVolume = sourceVolume;
    state->csbAmigaRuntimeSoundMixerVolume =
        (state->sfxVolume * sourceVolume + volumeMaximum / 2) / volumeMaximum;
    state->csbAmigaRuntimeSoundHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        if (m11_sdl_queue_samples(state, state->csbAmigaRuntimePcm.samples,
                                  state->csbAmigaRuntimePcm.sampleCount,
                                  state->csbAmigaRuntimeSoundMixerVolume)) {
            ++state->csbAmigaRuntimeSoundQueuedCount;
        }
    }
#endif
    return 1;
}

int M11_Audio_RenderCsbAmigaEndaPcm(
    const int8_t* source, size_t sourceBytes,
    unsigned char leftVolume, unsigned char rightVolume,
    float* interleavedStereo, size_t frameCapacity, size_t* outFrames)
{
    const uint64_t sourcePeriodRateNumerator =
        (uint64_t)M11_AUDIO_CSB_AMIGA_ANIM_DEVICE_PERIOD *
        M11_AUDIO_SAMPLE_RATE;
    /* ANIM.C F1223 calls F1248 with period 650 directly.
     * The CSB ENDA scheduler uses PAL VBlanks. */
    const uint64_t sourceClockHz = FIRESTAFF_AMG_AMIGA_PAL_CLOCK_HZ / 2u;
    size_t frames;
    size_t frame;
    unsigned int left = ((unsigned int)leftVolume + 1u) >> 2u;
    unsigned int right = ((unsigned int)rightVolume + 1u) >> 2u;

    if (outFrames) *outFrames = 0u;
    if (!source || sourceBytes == 0u || sourceBytes > 65535u ||
        !interleavedStereo || !outFrames || sourcePeriodRateNumerator == 0u ||
        sourceBytes > SIZE_MAX / sourcePeriodRateNumerator) {
        return 0;
    }
    frames = (size_t)((sourceBytes * sourcePeriodRateNumerator +
                       sourceClockHz - 1u) / sourceClockHz);
    if (frames == 0u || frames > frameCapacity || frames > 262144u ||
        frames > SIZE_MAX / (2u * sizeof(float))) return 0;
    for (frame = 0u; frame < frames; ++frame) {
        size_t sourceIndex = (size_t)((uint64_t)frame * sourceClockHz /
                                       sourcePeriodRateNumerator);
        float sample;
        if (sourceIndex >= sourceBytes) sourceIndex = sourceBytes - 1u;
        sample = (float)source[sourceIndex] / 128.0f;
        interleavedStereo[frame * 2u] = sample * ((float)left / 64.0f);
        interleavedStereo[frame * 2u + 1u] = sample * ((float)right / 64.0f);
    }
    *outFrames = frames;
    return 1;
}

int M11_Audio_PlayCsbAmigaEndaPcm(
    M11_AudioState* state, const int8_t* source, size_t sourceBytes,
    unsigned char leftVolume, unsigned char rightVolume,
    unsigned int sourceHash)
{
    const uint64_t sourcePeriodRateNumerator =
        (uint64_t)M11_AUDIO_CSB_AMIGA_ANIM_DEVICE_PERIOD *
        M11_AUDIO_SAMPLE_RATE;
    /* ANIM.C F1223 calls F1248 with period 650 directly.
     * The CSB ENDA scheduler uses PAL VBlanks. */
    const uint64_t sourceClockHz = FIRESTAFF_AMG_AMIGA_PAL_CLOCK_HZ / 2u;
    size_t frameCapacity;
    size_t frameCount = 0u;
    float* stereo;
    size_t sample;
    int accepted = 0;

    if (!state || !state->initialized || !source || sourceBytes == 0u ||
        sourceBytes > 65535u || sourceHash == 0u ||
        m11_fnv1a_bytes((const unsigned char*)source, (int)sourceBytes) !=
            sourceHash) {
        if (state) state->csbAmigaEndaSoundAccepted = 0;
        return 0;
    }
    frameCapacity = (size_t)((sourceBytes * sourcePeriodRateNumerator +
                              sourceClockHz - 1u) / sourceClockHz);
    if (frameCapacity == 0u || frameCapacity > 262144u ||
        frameCapacity > SIZE_MAX / (2u * sizeof(float))) {
        state->csbAmigaEndaSoundAccepted = 0;
        return 0;
    }
    stereo = (float*)malloc(frameCapacity * 2u * sizeof(float));
    if (!stereo) {
        state->csbAmigaEndaSoundAccepted = 0;
        return 0;
    }
    if (!M11_Audio_RenderCsbAmigaEndaPcm(
            source, sourceBytes, leftVolume, rightVolume,
            stereo, frameCapacity, &frameCount)) {
        free(stereo);
        state->csbAmigaEndaSoundAccepted = 0;
        return 0;
    }
    for (sample = 0u; sample < frameCount * 2u; ++sample) {
        stereo[sample] *= (float)state->sfxVolume / M11_AUDIO_VOLUME_MAX;
    }

    state->csbAmigaEndaSoundAccepted = 1;
    state->csbAmigaEndaSoundByteCount = (int)sourceBytes;
    state->csbAmigaEndaSoundLeftVolume = ((int)leftVolume + 1) >> 2;
    state->csbAmigaEndaSoundRightVolume = ((int)rightVolume + 1) >> 2;
    state->csbAmigaEndaSoundDevicePeriod =
        M11_AUDIO_CSB_AMIGA_ANIM_DEVICE_PERIOD;
    state->csbAmigaEndaSoundHash = sourceHash;
    accepted = 1;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 &&
        m11_sdl_audio_backend_enabled()) {
        SDL_AudioStream* stream =
            (SDL_AudioStream*)state->csbAmigaEndaStereoStream;
        if (!stream) {
            SDL_AudioSpec spec;
            SDL_zero(spec);
            spec.format = SDL_AUDIO_F32;
            spec.channels = 2;
            spec.freq = M11_AUDIO_SAMPLE_RATE;
            stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
                Firestaff_AudioDevice_ResolvePlayback(), &spec, NULL, NULL);
            if (stream) {
                state->csbAmigaEndaStereoStream = stream;
                (void)SDL_SetAudioStreamGain(stream,
                    (float)state->masterVolume / M11_AUDIO_VOLUME_MAX);
                if (state->hostPaused) {
                    state->hostResumeCsbAmigaEndaStereoStream = 1;
                } else if (!SDL_ResumeAudioStreamDevice(stream)) {
                    SDL_DestroyAudioStream(stream);
                    state->csbAmigaEndaStereoStream = NULL;
                    stream = NULL;
                }
            }
        }
        /* F1223/F1248 starts the new sample on the same Paula pair.
         * F1240 stops the previous equal-priority sample before starting
         * this one. SDL streams otherwise append the new cue behind it. */
        if (stream && SDL_ClearAudioStream(stream) &&
            SDL_PutAudioStreamData(stream, stereo,
                (int)(frameCount * 2u * sizeof(float)))) {
            ++state->csbAmigaEndaSoundQueuedCount;
        }
    }
#endif
    free(stereo);
    return accepted;
}

int M11_Audio_PlayCsbAmigaRuntimePcmAtSourceVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash, int sourceVolume)
{
    return m11_play_amiga_runtime_pcm(state, source, sourceBytes,
        sourcePeriod, sourceHash, sourceVolume, 1, 3, 0, 3579545u);
}

int M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash, int paulaVolume)
{
    /* SOUND.C F0060:1108-1109 and F0709:417-418 pass native Paula
     * channel volumes. Equal left/right values must retain all 65 steps,
     * including silence; asymmetric stereo remains a separate path. */
    return m11_play_amiga_runtime_pcm(state, source, sourceBytes,
        sourcePeriod, sourceHash, paulaVolume, 0, 64, 0, 3579545u);
}

int M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
    const unsigned char* source, size_t sourceBytes, int sourcePeriod,
    unsigned char leftVolume, unsigned char rightVolume,
    float* interleavedStereo, size_t frameCapacity, size_t* outFrames)
{
    /* CSB's native entrance scheduler uses PAL VBlanks and the PAL
     * Paula clock. SOUND.C F0709 supplies the integer device period. */
    const uint64_t amigaClockHz = FIRESTAFF_AMG_AMIGA_PAL_CLOCK_HZ / 2u;
    const uint64_t periodNumerator = 72800u;
    uint64_t devicePeriod;
    uint64_t frameDenominator;
    size_t frames;
    size_t frame;
    if (outFrames) *outFrames = 0u;
    if (!source || sourceBytes == 0u || sourceBytes > 65535u ||
        sourcePeriod <= 0 || sourcePeriod > 65535 ||
        leftVolume > 64u || rightVolume > 64u || !interleavedStereo ||
        !outFrames) return 0;
    devicePeriod = periodNumerator / (unsigned)sourcePeriod;
    if (devicePeriod == 0u) return 0;
    /* Paula advances one byte per device period. Keep the clock ratio
     * intact so fractional Hz do not accumulate into sample-time drift. */
    frameDenominator = devicePeriod * M11_AUDIO_SAMPLE_RATE;
    frames = (size_t)(((uint64_t)sourceBytes * frameDenominator +
                       amigaClockHz - 1u) / amigaClockHz);
    if (frames == 0u || frames > frameCapacity || frames > 262144u ||
        frames > SIZE_MAX / (2u * sizeof(float))) return 0;
    for (frame = 0u; frame < frames; ++frame) {
        size_t sourceIndex = (size_t)((uint64_t)frame * amigaClockHz /
                                       frameDenominator);
        float sample;
        if (sourceIndex >= sourceBytes) sourceIndex = sourceBytes - 1u;
        sample = (float)(int8_t)source[sourceIndex] / 128.0f;
        interleavedStereo[frame * 2u] = sample * ((float)leftVolume / 64.0f);
        interleavedStereo[frame * 2u + 1u] = sample * ((float)rightVolume / 64.0f);
    }
    *outFrames = frames;
    return 1;
}

int M11_Audio_PlayCsbAmigaRuntimePcmAtPaulaStereoVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int sourcePeriod, unsigned int sourceHash,
    unsigned char leftVolume, unsigned char rightVolume)
{
    const uint64_t sourceClockHz = FIRESTAFF_AMG_AMIGA_PAL_CLOCK_HZ / 2u;
    uint64_t devicePeriod;
    uint64_t frameDenominator;
    size_t capacity;
    size_t frames = 0u;
    float* stereo;
    size_t sample;
    int accepted = 0;
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        sourceBytes > 65535 || sourceHash == 0u ||
        m11_fnv1a_bytes(source, sourceBytes) != sourceHash ||
        sourcePeriod <= 0) {
        if (state) state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    devicePeriod = 72800u / (unsigned)sourcePeriod;
    if (devicePeriod == 0u) {
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    frameDenominator = devicePeriod * M11_AUDIO_SAMPLE_RATE;
    capacity = (size_t)(((uint64_t)sourceBytes * frameDenominator +
                         sourceClockHz - 1u) / sourceClockHz);
    if (capacity == 0u || capacity > 262144u ||
        capacity > SIZE_MAX / (2u * sizeof(float))) {
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    stereo = (float*)malloc(capacity * 2u * sizeof(float));
    if (!stereo) {
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    if (!M11_Audio_RenderCsbAmigaRuntimePcmAtPaulaStereoVolume(
            source, (size_t)sourceBytes, sourcePeriod, leftVolume,
            rightVolume, stereo, capacity, &frames)) {
        free(stereo);
        state->csbAmigaRuntimeSoundAccepted = 0;
        return 0;
    }
    for (sample = 0u; sample < frames * 2u; ++sample)
        stereo[sample] *= (float)state->sfxVolume / M11_AUDIO_VOLUME_MAX;
    state->csbAmigaRuntimeSoundAccepted = 1;
    state->csbAmigaRuntimeSoundByteCount = sourceBytes;
    state->csbAmigaRuntimeSoundPeriod = sourcePeriod;
    state->csbAmigaRuntimeSoundSourceVolume =
        ((int)leftVolume + (int)rightVolume) / 2;
    state->csbAmigaRuntimeSoundMixerVolume =
        (state->sfxVolume * state->csbAmigaRuntimeSoundSourceVolume + 32) / 64;
    state->csbAmigaRuntimeSoundHash = sourceHash;
    accepted = 1;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 &&
        m11_sdl_audio_backend_enabled()) {
        int slot = -1;
        int waitForPair = 0;
        SDL_AudioStream* stream;
        for (int i = 0; i < 2; ++i) {
            SDL_AudioStream* candidate = (SDL_AudioStream*)
                state->csbAmigaRuntimeStereoStream[i];
            if (!candidate || (SDL_GetAudioStreamQueued(candidate) == 0 &&
                               SDL_GetAudioStreamAvailable(candidate) == 0)) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            int total0 = state->csbAmigaRuntimeLeftVolume[0] +
                         state->csbAmigaRuntimeRightVolume[0];
            int total1 = state->csbAmigaRuntimeLeftVolume[1] +
                         state->csbAmigaRuntimeRightVolume[1];
            int class0 = total0 > 25 ? 2 : total0 < 15 ? 0 : 1;
            int class1 = total1 > 25 ? 2 : total1 < 15 ? 0 : 1;
            /* SOUND.C F0060/F0502 selects pair 2 only when pair 1
             * is louder. ADCMD_FINISH/WaitIO then drains the chosen pair. */
            slot = class0 > class1 ? 1 : 0;
            waitForPair = 1;
        }
        stream = (SDL_AudioStream*)state->csbAmigaRuntimeStereoStream[slot];
        if (waitForPair && m11_dm1_a36_wait_for_pair(state, stream) == 0) {
            free(stereo);
            state->csbAmigaRuntimeSoundAccepted = 0;
            return 0;
        }
        if (!stream) {
            SDL_AudioSpec spec;
            SDL_zero(spec);
            spec.format = SDL_AUDIO_F32;
            spec.channels = 2;
            spec.freq = M11_AUDIO_SAMPLE_RATE;
            stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(
                Firestaff_AudioDevice_ResolvePlayback(), &spec, NULL, NULL);
            if (stream) {
                state->csbAmigaRuntimeStereoStream[slot] = stream;
                (void)SDL_SetAudioStreamGain(stream,
                    (float)state->masterVolume / M11_AUDIO_VOLUME_MAX);
                if (state->hostPaused) {
                    state->hostResumeCsbAmigaRuntimeStereoStream[slot] = 1;
                } else if (!SDL_ResumeAudioStreamDevice(stream)) {
                    SDL_DestroyAudioStream(stream);
                    state->csbAmigaRuntimeStereoStream[slot] = NULL;
                    stream = NULL;
                }
            }
        }
        if (stream && SDL_PutAudioStreamData(stream, stereo,
                (int)(frames * 2u * sizeof(float)))) {
            state->csbAmigaRuntimeLeftVolume[slot] = leftVolume;
            state->csbAmigaRuntimeRightVolume[slot] = rightVolume;
            ++state->csbAmigaRuntimeSoundQueuedCount;
        } else {
            accepted = 0;
            state->csbAmigaRuntimeSoundAccepted = 0;
        }
    }
#endif
    free(stereo);
    if (accepted) state->lastSoundIndex = -1;
    return accepted;
}

int M11_Audio_PlayAmigaDmaPcmAtPaulaVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int devicePeriod, unsigned int sourceHash, int paulaVolume)
{
    return m11_play_amiga_runtime_pcm(state, source, sourceBytes,
        devicePeriod, sourceHash, paulaVolume, 0, 64, 1, 3579545u);
}

int M11_Audio_PlayAmigaDmaPalPcmAtPaulaVolume(
    M11_AudioState* state, const unsigned char* source, int sourceBytes,
    int devicePeriod, unsigned int sourceHash, int paulaVolume)
{
    /* The CSB SWSH startup presenter uses PAL WaitTOF cadence. Match
     * its Paula clock to that video mode rather than the NTSC clock. */
    return m11_play_amiga_runtime_pcm(state, source, sourceBytes,
        devicePeriod, sourceHash, paulaVolume, 0, 64, 1,
        FIRESTAFF_AMG_AMIGA_PAL_CLOCK_HZ / 2u);
}

int M11_Audio_PlayCsbFmtownsRuntimePcm(
    M11_AudioState* state, const int8_t* source, int sourceBytes,
    int sourceVolume, unsigned int sourceHash)
{
    const unsigned int sourceRate = 5500u;
    unsigned int outputCount;
    unsigned int outputIndex;

    /* ReDMCSB TOWNSIO.C F0709 reads the record's BE16 sample count and
     * F0060 feeds those signed bytes to the Towns PCM driver at 5500 Hz. */
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        sourceVolume <= 0 || sourceVolume > 127 || sourceHash == 0u ||
        m11_fnv1a_bytes((const unsigned char*)source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->csbFmtownsRuntimePcm);
            state->csbFmtownsRuntimeSoundAccepted = 0;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   sourceRate - 1u) / sourceRate;
    if (outputCount == 0u || outputCount > 262144u ||
        !m11_sound_reserve(&state->csbFmtownsRuntimePcm, (int)outputCount)) {
        m11_sound_clear(&state->csbFmtownsRuntimePcm);
        state->csbFmtownsRuntimeSoundAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            (outputIndex * sourceRate) / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes) {
            sourceIndex = (unsigned int)sourceBytes - 1u;
        }
        state->csbFmtownsRuntimePcm.samples[outputIndex] =
            (float)source[sourceIndex] / 128.0f;
    }
    state->csbFmtownsRuntimePcm.sampleCount = (int)outputCount;
    state->csbFmtownsRuntimeSoundAccepted = 1;
    state->csbFmtownsRuntimeSoundByteCount = sourceBytes;
    state->csbFmtownsRuntimeSoundSourceVolume = sourceVolume;
    /* ReDMCSB SOUND.C:1571-1576 uses the Towns driver range 1..127,
     * not the neighbouring PC branch's 1..3 distance scale. */
    state->csbFmtownsRuntimeSoundMixerVolume =
        (state->sfxVolume * sourceVolume + 63) / 127;
    state->csbFmtownsRuntimeSoundHash = sourceHash;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream) {
        if (m11_sdl_queue_samples(state, state->csbFmtownsRuntimePcm.samples,
                                  state->csbFmtownsRuntimePcm.sampleCount,
                                  state->csbFmtownsRuntimeSoundMixerVolume)) {
            ++state->csbFmtownsRuntimeSoundQueuedCount;
        }
    }
#endif
    return 1;
}

int M11_Audio_PlayCsbFmtownsAnmPcm(
    M11_AudioState* state, const int8_t* source, int sourceBytes,
    int sourceRateHz, int sourceVolume, unsigned int sourceHash)
{
    unsigned int outputCount;
    unsigned int outputIndex;

    /* ReDMCSB ANIM.C F2275 lines 2247-2257 selects an SD record by SO;
     * TOWNSIO.C F0060 converts the source to RF5C68 sign-magnitude
     * before playback. The host needs linear PCM.  Resampling is host transport only. */
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        sourceRateHz != 5500 || (sourceVolume != 100 && sourceVolume != 64) ||
        sourceHash == 0u ||
        m11_fnv1a_bytes((const unsigned char*)source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->csbFmtownsAnmPcm);
            state->csbFmtownsAnmSoundAccepted = 0;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   (unsigned int)sourceRateHz - 1u) /
                  (unsigned int)sourceRateHz;
    if (outputCount == 0u || outputCount > 131072u ||
        !m11_sound_reserve(&state->csbFmtownsAnmPcm, (int)outputCount)) {
        m11_sound_clear(&state->csbFmtownsAnmPcm);
        state->csbFmtownsAnmSoundAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex = outputIndex * (unsigned int)sourceRateHz /
                                   M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes)
            sourceIndex = (unsigned int)sourceBytes - 1u;
        state->csbFmtownsAnmPcm.samples[outputIndex] =
            (float)csb_v1_fmtowns_anm_pcm_sample((uint8_t)source[sourceIndex]) / 128.0f *
            /* F31 SWSH calls F0060 with volume 64. Keep the existing ANM
             * transport normalization for its separate volume-100 path. */
            (sourceVolume == 64 ? 64.0f / 127.0f : 1.0f);
    }
    state->csbFmtownsAnmPcm.sampleCount = (int)outputCount;
    state->csbFmtownsAnmSoundAccepted = 1;
    state->csbFmtownsAnmSoundByteCount = sourceBytes;
    state->csbFmtownsAnmSoundSampleRateHz = sourceRateHz;
    state->csbFmtownsAnmSoundSourceVolume = sourceVolume;
    state->csbFmtownsAnmSoundHash = sourceHash;
    ++state->csbFmtownsAnmSoundPlayCount;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream &&
        m11_sdl_queue_samples(state, state->csbFmtownsAnmPcm.samples,
                              state->csbFmtownsAnmPcm.sampleCount,
                              state->sfxVolume)) {
        ++state->csbFmtownsAnmSoundQueuedCount;
    }
#endif
    return 1;
}

int M11_Audio_PlayDm2FmtownsTitlePcm(M11_AudioState* state,
                                     const int8_t* source,
                                     int sourceBytes,
                                     int sourceRateHz,
                                     unsigned int sourceHash)
{
    unsigned int outputCount;
    unsigned int outputIndex;

    /* HME-242 TITLE's SD is converted in place with +0x80 at 0759:0EBF,
     * then every SO calls _0759_0739(sample, 0xff, 5500) at 0759:0EF0.
     * Centring the original signed bytes around zero is the identical sample
     * domain after that unsigned conversion. The SDL resample is transport
     * only and deliberately has no SO-byte-derived stereo or gain path. */
    if (!state || !state->initialized || !source ||
        sourceBytes != M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_BYTES ||
        sourceRateHz != M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_RATE ||
        sourceHash != M11_AUDIO_DM2_FMTOWNS_TITLE_SAMPLE_FNV1A ||
        m11_fnv1a_bytes((const unsigned char*)source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->dm2FmtownsTitlePcm);
            state->dm2FmtownsTitleSoundAccepted = 0;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   (unsigned int)sourceRateHz - 1u) /
                  (unsigned int)sourceRateHz;
    if (outputCount == 0u || outputCount > 65536u ||
        !m11_sound_reserve(&state->dm2FmtownsTitlePcm, (int)outputCount)) {
        m11_sound_clear(&state->dm2FmtownsTitlePcm);
        state->dm2FmtownsTitleSoundAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex = outputIndex * (unsigned int)sourceRateHz /
                                   M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes)
            sourceIndex = (unsigned int)sourceBytes - 1u;
        state->dm2FmtownsTitlePcm.samples[outputIndex] =
            (float)source[sourceIndex] / 128.0f;
    }
    state->dm2FmtownsTitlePcm.sampleCount = (int)outputCount;
    state->dm2FmtownsTitleSoundAccepted = 1;
    state->dm2FmtownsTitleSoundByteCount = sourceBytes;
    state->dm2FmtownsTitleSoundHash = sourceHash;
    ++state->dm2FmtownsTitleSoundPlayCount;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream &&
        m11_sdl_queue_samples(state, state->dm2FmtownsTitlePcm.samples,
                              state->dm2FmtownsTitlePcm.sampleCount,
                              state->sfxVolume)) {
        ++state->dm2FmtownsTitleSoundQueuedCount;
    }
#endif
    return 1;
}

int M11_Audio_PlayDm2MacSndPcm(M11_AudioState* state,
                               const int8_t* source,
                               int sourceBytes,
                               int sourceRateHz,
                               int resourceId,
                               unsigned int sourceHash)
{
    unsigned int outputCount;
    unsigned int outputIndex;
    if (!state || !state->initialized || !source || sourceBytes <= 0 ||
        sourceRateHz <= 0 || sourceRateHz > 200000 || resourceId < 0 ||
        sourceHash == 0u ||
        m11_fnv1a_bytes((const unsigned char*)source, sourceBytes) != sourceHash) {
        if (state) {
            m11_sound_clear(&state->dm2MacSndPcm);
            state->dm2MacSndAccepted = 0;
        }
        return 0;
    }
    outputCount = ((unsigned int)sourceBytes * M11_AUDIO_SAMPLE_RATE +
                   (unsigned int)sourceRateHz - 1u) /
                  (unsigned int)sourceRateHz;
    if (outputCount == 0u || outputCount > 262144u ||
        !m11_sound_reserve(&state->dm2MacSndPcm, (int)outputCount)) {
        m11_sound_clear(&state->dm2MacSndPcm);
        state->dm2MacSndAccepted = 0;
        return 0;
    }
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            outputIndex * (unsigned int)sourceRateHz / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceBytes)
            sourceIndex = (unsigned int)sourceBytes - 1u;
        state->dm2MacSndPcm.samples[outputIndex] =
            (float)source[sourceIndex] / 128.0f;
    }
    state->dm2MacSndPcm.sampleCount = (int)outputCount;
    state->dm2MacSndAccepted = 1;
    state->dm2MacSndByteCount = sourceBytes;
    state->dm2MacSndRateHz = sourceRateHz;
    state->dm2MacSndResourceId = resourceId;
    state->dm2MacSndHash = sourceHash;
    ++state->dm2MacSndPlayCount;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3 && state->sdlStream &&
        m11_sdl_queue_samples(state, state->dm2MacSndPcm.samples,
                              state->dm2MacSndPcm.sampleCount,
                              state->sfxVolume)) {
        ++state->dm2MacSndQueuedCount;
    }
#endif
    return 1;
}

int M11_Audio_StopDm2MacMovie(M11_AudioState* state)
{
    int ok = 1;
    if (!state || !state->initialized) return 0;
#if M11_HAVE_SDL_AUDIO
    if (state->movieStream) {
        if (SDL_GetAudioStreamDevice((SDL_AudioStream*)state->movieStream) &&
            !SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->movieStream)) ok = 0;
        if (!SDL_ClearAudioStream((SDL_AudioStream*)state->movieStream)) ok = 0;
    }
#endif
    state->hostResumeMovieStream = 0;
    return ok;
}

int M11_Audio_Dm2MacMovieDrained(M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    if (state && state->movieStream) {
        SDL_AudioStream* stream = (SDL_AudioStream*)state->movieStream;
        (void)SDL_FlushAudioStream(stream);
        return SDL_GetAudioStreamQueued(stream) <= 0 && SDL_GetAudioStreamAvailable(stream) <= 0;
    }
#else
    (void)state;
#endif
    return 1;
}

int M11_Audio_PlayDm2MacMoviePcm(M11_AudioState* state,
                                 const int16_t* source,
                                 int sourceSamples,
                                 int sourceRateHz)
{
    unsigned int outputCount;
    unsigned int outputIndex;
    if (!state || !state->initialized || !source || sourceSamples <= 0 ||
        sourceRateHz <= 0 || sourceRateHz > 200000) return 0;
    outputCount = ((unsigned int)sourceSamples * M11_AUDIO_SAMPLE_RATE +
                   (unsigned int)sourceRateHz - 1u) /
                  (unsigned int)sourceRateHz;
    if (outputCount == 0u || outputCount > 524288u ||
        !m11_sound_reserve(&state->dm2MacMoviePcm, (int)outputCount)) return 0;
    for (outputIndex = 0u; outputIndex < outputCount; ++outputIndex) {
        unsigned int sourceIndex =
            outputIndex * (unsigned int)sourceRateHz / M11_AUDIO_SAMPLE_RATE;
        if (sourceIndex >= (unsigned int)sourceSamples)
            sourceIndex = (unsigned int)sourceSamples - 1u;
        state->dm2MacMoviePcm.samples[outputIndex] =
            (float)source[sourceIndex] / 32768.0f;
    }
    state->dm2MacMoviePcm.sampleCount = (int)outputCount;
#if M11_HAVE_SDL_AUDIO
    if (state->backend == M11_AUDIO_BACKEND_SDL3) {
        SDL_AudioStream* stream = (SDL_AudioStream*)state->movieStream;
        if (!stream) {
            SDL_AudioSpec spec;
            SDL_zero(spec);
            spec.format = SDL_AUDIO_F32;
            spec.channels = 1;
            spec.freq = M11_AUDIO_SAMPLE_RATE;
            stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(Firestaff_AudioDevice_ResolvePlayback(),
                                                &spec, NULL, NULL);
            if (!stream) return 1; /* Keep the original visual timeline without a device. */
            state->movieStream = stream;
        }
        /* QuickTime supplies a complete film mix. Host master gain applies
         * live; music/SFX controls cannot separate that source mixture. */
        if (!SDL_SetAudioStreamGain(stream, (float)state->masterVolume / M11_AUDIO_VOLUME_MAX) ||
            !SDL_PutAudioStreamData(stream, state->dm2MacMoviePcm.samples,
                                    state->dm2MacMoviePcm.sampleCount * (int)sizeof(float))) return 0;
        state->queuedSampleCount += state->dm2MacMoviePcm.sampleCount;
        if (state->hostPaused) state->hostResumeMovieStream = 1;
        else if (SDL_GetAudioStreamDevice(stream) && !SDL_ResumeAudioStreamDevice(stream)) return 0;
    }
#endif
    return 1;
}

int M11_Audio_RequestSourceMusicTrack(M11_AudioState* state, int musicTrackId) {
    if (!state || !state->initialized) return 0;
    state->lastMusicTrackId = musicTrackId;
    /* PC34 MUSIC.C F0741:579 routes CD track numbers through IO.C
     * F0719:3956 to IBMIO.C F8123:2080-2083, an empty driver operation.
     * SONG.DAT belongs to the separate SELECTOR.C F8367/F8368 sequence;
     * a positive CD request must never substitute the title score.
     * FM Towns CDDA has its own PlayCdda transport and does not use this API. */
    if (musicTrackId == 0) return m11_stop_original_music(state);
    return 1;
}

int M11_Audio_SetTitleMusicEnabled(M11_AudioState* state, int enabled) {
    if (!state || !state->initialized) return 0;
    state->titleMusicEnabled = enabled ? 1 : 0;
    if (!state->titleMusicEnabled) return m11_stop_original_music(state);
    /* Enabling permits the next source request; it never replays stale PCM. */
    return 1;
}

int M11_Audio_TitleMusicEnabled(const M11_AudioState* state) {
    return (state && state->titleMusicEnabled) ? 1 : 0;
}

static int m11_refill_title_music(M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    SDL_AudioStream* stream = (SDL_AudioStream*)state->musicStream;
    const M11_SoundBuffer* music = state->titleMusicOverrideActive
        ? &state->titleMusicOverride : &state->titleMusic;
    int loopStart = state->titleMusicOverrideActive
        ? 0 : state->originalSongLoopStartSample;
    int queued;
    int remaining;
    if (!stream || !state->titleMusicLoopActive) return 1;
    queued = SDL_GetAudioStreamQueued(stream);
    if (queued < 0) return 0;
    remaining = M11_AUDIO_TITLE_QUEUE_SAMPLES - queued / (int)sizeof(float);
    while (remaining > 0) {
        int count;
        if (state->titleMusicCursor >= music->sampleCount)
            state->titleMusicCursor = loopStart;
        count = music->sampleCount - state->titleMusicCursor;
        if (count > remaining) count = remaining;
        if (count <= 0 || !SDL_PutAudioStreamData(stream,
                music->samples + state->titleMusicCursor,
                count * (int)sizeof(float))) return 0;
        state->titleMusicCursor += count;
        remaining -= count;
        if (state->queuedSampleCount <= INT_MAX - count)
            state->queuedSampleCount += count;
        else state->queuedSampleCount = INT_MAX;
    }
#else
    (void)state;
#endif
    return 1;
}

int M11_Audio_PumpTitleMusic(M11_AudioState* state)
{
    if (!state || !state->initialized) return 0;
    if (!state->titleMusicLoopActive || state->hostPaused) return 1;
    if (!m11_refill_title_music(state)) {
        (void)m11_stop_original_music(state);
        return 0;
    }
    return 1;
}

int M11_Audio_PlayTitleMusic(M11_AudioState* state) {
    const M11_SoundBuffer* music;
    if (!state || !state->initialized) return 0;
    if (!state->titleMusicEnabled) return 0;
    music = state->titleMusicOverrideActive
        ? &state->titleMusicOverride : &state->titleMusic;
    if (!state->originalSongAvailable || music->sampleCount <= 0) return 0;
    state->titleMusicPlayRequestCount += 1;

    if (state->backend != M11_AUDIO_BACKEND_SDL3) {
        return 0;
    }

#if M11_HAVE_SDL_AUDIO
    {
        SDL_AudioStream* stream = (SDL_AudioStream*)state->musicStream;
        SDL_AudioSpec spec;
        float gain = ((float)state->masterVolume / M11_AUDIO_VOLUME_MAX) *
                     ((float)state->musicVolume / M11_AUDIO_VOLUME_MAX);
        if (music->sampleCount > INT_MAX / (int)sizeof(float)) return 0;
        if (!stream) {
            SDL_zero(spec);
            spec.format = SDL_AUDIO_F32;
            spec.channels = 1;
            spec.freq = M11_AUDIO_SAMPLE_RATE;
            stream = FIRESTAFF_M11_SDL_OPEN_AUDIO_DEVICE_STREAM(Firestaff_AudioDevice_ResolvePlayback(),
                                                &spec, NULL, NULL);
            if (!stream) return 0;
            state->musicStream = stream;
        }
        /* A source play request replaces the prior track. Pausing while
         * replacing prevents a device callback consuming the new sequence
         * before both its source data and live gain are installed. */
        if (!m11_stop_original_music(state) ||
            !SDL_SetAudioStreamGain(stream, gain)) return 0;
        state->titleMusicLoopActive = 1;
        if (!m11_refill_title_music(state)) {
            (void)m11_stop_original_music(state);
            return 0;
        }
        if (state->hostPaused) {
            state->hostResumeMusicStream = 1;
        } else if (!SDL_ResumeAudioStreamDevice(stream)) {
            (void)m11_stop_original_music(state);
            return 0;
        }
        state->titleMusicQueuedCount += 1;
        return 1;
    }
#endif

    return 0;
}

int M11_Audio_OriginalSnd3Available(const M11_AudioState* state) {
    return (state && state->originalSnd3Available) ? 1 : 0;
}

int M11_Audio_OriginalSongAvailable(const M11_AudioState* state) {
    return (state && state->originalSongAvailable) ? 1 : 0;
}

int M11_Audio_BindOriginalSnd3Path(M11_AudioState* state,
                                   const char* graphicsDatPath) {
    unsigned int i;
    if (!state || !state->initialized ||
        getenv("FIRESTAFF_AUDIO_DISABLE_ORIGINAL_SND3")) {
        return 0;
    }
    /* A startup receipt for a non-PC34/invalid source must not leave the
     * earlier default bank active for the newly selected game. */
    for (i = 0; i < M11_AUDIO_ORIGINAL_SOUND_COUNT; ++i) {
        m11_sound_free(&state->originalSounds[i]);
    }
    state->originalSnd3LoadedCount = 0;
    state->originalSnd3Available = 0;
    return m11_load_original_snd3_path(state, graphicsDatPath);
}

int M11_Audio_BindOriginalSongPath(M11_AudioState* state,
                                   const char* songDatPath) {
    if (!state || !state->initialized) return 0;
    m11_clear_original_song(state);
    if (getenv("FIRESTAFF_AUDIO_DISABLE_ORIGINAL_SONG")) return 0;
    return m11_load_original_song_path(state, songDatPath);
}

int M11_Audio_SetTitleMusicOverrideWav(M11_AudioState* state,
                                       const char* wavPath) {
    M11_SoundBuffer replacement;
    if (!state || !state->initialized) return 0;
    if (!wavPath || !wavPath[0]) {
        m11_sound_free(&state->titleMusicOverride);
        state->titleMusicOverrideActive = 0;
        return 1;
    }
    /* A corrupt replacement must never leave an older file selected. */
    m11_sound_free(&state->titleMusicOverride);
    state->titleMusicOverrideActive = 0;
    memset(&replacement, 0, sizeof(replacement));
    if (!m11_load_wav_to_stream(&replacement, wavPath,
                                M11_AUDIO_TITLE_OVERRIDE_MAX_SECONDS)) {
        m11_sound_free(&replacement);
        return 0;
    }
    m11_sound_free(&state->titleMusicOverride);
    state->titleMusicOverride = replacement;
    state->titleMusicOverrideActive = 1;
    return 1;
}

int M11_Audio_SoundPackAvailable(const M11_AudioState* state) {
    return (state && state->soundPackAvailable) ? 1 : 0;
}

#include "nexus_v1_sound.h"

int M11_Audio_ConvertRedBookPcmToS16Le(const uint8_t *source,
                                       uint8_t *destination,
                                       size_t byte_count)
{
    if (!source || !destination || byte_count == 0u ||
        (byte_count & 3u) != 0u) {
        return 0;
    }
    /* The authenticated FM Towns DM1, CSB and DM2 BIN/IMG audio sectors
     * already contain little-endian signed 16-bit stereo PCM. SDL's
     * S16LE stream consumes those bytes directly. Reversing each word
     * changes a smooth source waveform into full-scale discontinuities. */
    memcpy(destination, source, byte_count);
    return 1;
}

int M11_Audio_PlayCdda(M11_AudioState* state,
                       const uint8_t *pcm_data, size_t pcm_size,
                       int loop)
{
#if M11_HAVE_SDL_AUDIO
    uint8_t *little_endian_pcm;

    if (!state || !pcm_data || pcm_size < 4 || !state->cddaStream)
        return 0;
    if (pcm_size % 4u != 0u) return 0;

    /* Keep an owned copy for the stream's optional repeat callback. The
     * source sectors are already SDL_AUDIO_S16LE, as checked above; SDL
     * copies the queued data before this function returns. */
    little_endian_pcm = (uint8_t *)malloc(pcm_size);
    if (!little_endian_pcm) return 0;
    if (!M11_Audio_ConvertRedBookPcmToS16Le(pcm_data, little_endian_pcm,
                                            pcm_size)) {
        free(little_endian_pcm);
        return 0;
    }

    /* A later F0719 request replaces a paused F0740 track.  SDL keeps the
     * dedicated device paused across ClearAudioStream, so resume it before
     * queuing the next source-owned Red Book span. */
    if (state->cddaPaused && !state->hostPaused &&
        !SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->cddaStream)) {
        free(little_endian_pcm);
        return 0;
    }

    if (!SDL_LockAudioStream((SDL_AudioStream*)state->cddaStream)) {
        free(little_endian_pcm);
        return 0;
    }
    SDL_ClearAudioStream((SDL_AudioStream*)state->cddaStream);
    free(state->cddaLoopPcm);
    state->cddaLoopPcm = NULL;
    state->cddaLoopPcmSize = 0;
    state->cddaLoopCursor = 0;
    state->cddaLoopRefillCount = 0;
    if (!SDL_PutAudioStreamData((SDL_AudioStream*)state->cddaStream,
                                little_endian_pcm, (int)pcm_size)) {
        SDL_UnlockAudioStream((SDL_AudioStream*)state->cddaStream);
        free(little_endian_pcm);
        return 0;
    }
    if (loop) {
        state->cddaLoopPcm = little_endian_pcm;
        state->cddaLoopPcmSize = pcm_size;
    } else {
        free(little_endian_pcm);
    }
    SDL_UnlockAudioStream((SDL_AudioStream*)state->cddaStream);
    state->cddaPlaying = 1;
    state->cddaPaused = 0;
    if (state->hostPaused) state->hostResumeCddaStream = 1;
    return 1;
#else
    (void)state; (void)pcm_data; (void)pcm_size; (void)loop;
    return 0;
#endif
}

int M11_Audio_SetHostPaused(M11_AudioState* state, int paused)
{
    int ok = 1;
    if (!state || !state->initialized) return 0;
    paused = paused ? 1 : 0;
#if M11_HAVE_SDL_AUDIO
    if (paused) {
        /* Remember only transitions owned by the host. In particular an
         * F0740-paused CDDA device must stay paused after focus returns. */
        state->hostPaused = 1;
        if (state->iigsStream &&
            !SDL_AudioStreamDevicePaused((SDL_AudioStream*)state->iigsStream)) {
            if (SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->iigsStream))
                state->hostResumeIigsStream = 1;
            else ok = 0;
        }
        for (int streamIndex = 0; streamIndex < 2; ++streamIndex) {
            SDL_AudioStream* stream = (SDL_AudioStream*)
                state->dm1AmigaStereoStream[streamIndex];
            if (stream && !SDL_AudioStreamDevicePaused(stream)) {
                if (SDL_PauseAudioStreamDevice(stream))
                    state->hostResumeDm1AmigaStereoStream[streamIndex] = 1;
                else ok = 0;
            }
        }
        if (state->csbAmigaEndaStereoStream &&
            !SDL_AudioStreamDevicePaused(
                (SDL_AudioStream*)state->csbAmigaEndaStereoStream)) {
            if (SDL_PauseAudioStreamDevice(
                    (SDL_AudioStream*)state->csbAmigaEndaStereoStream))
                state->hostResumeCsbAmigaEndaStereoStream = 1;
            else ok = 0;
        }
        for (int i = 0; i < 2; ++i) {
            SDL_AudioStream* stream =
                (SDL_AudioStream*)state->csbAmigaRuntimeStereoStream[i];
            if (stream && !SDL_AudioStreamDevicePaused(stream)) {
                if (SDL_PauseAudioStreamDevice(stream))
                    state->hostResumeCsbAmigaRuntimeStereoStream[i] = 1;
                else ok = 0;
            }
        }
        if (state->sdlStream &&
            !SDL_AudioStreamDevicePaused((SDL_AudioStream*)state->sdlStream)) {
            if (SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->sdlStream))
                state->hostResumeSdlStream = 1;
            else ok = 0;
        }
        if (state->musicStream &&
            !SDL_AudioStreamDevicePaused((SDL_AudioStream*)state->musicStream)) {
            if (SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->musicStream))
                state->hostResumeMusicStream = 1;
            else ok = 0;
        }
        if (state->movieStream &&
            !SDL_AudioStreamDevicePaused((SDL_AudioStream*)state->movieStream)) {
            if (SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->movieStream))
                state->hostResumeMovieStream = 1;
            else ok = 0;
        }
        if (state->cddaStream &&
            !SDL_AudioStreamDevicePaused((SDL_AudioStream*)state->cddaStream)) {
            if (SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->cddaStream))
                state->hostResumeCddaStream = 1;
            else ok = 0;
        }
    } else {
        if (state->hostResumeIigsStream) {
            if (!state->iigsStream || SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->iigsStream))
                state->hostResumeIigsStream = 0;
            else ok = 0;
        }
        for (int streamIndex = 0; streamIndex < 2; ++streamIndex) {
            if (state->hostResumeDm1AmigaStereoStream[streamIndex]) {
                if (!state->dm1AmigaStereoStream[streamIndex] ||
                    SDL_ResumeAudioStreamDevice((SDL_AudioStream*)
                        state->dm1AmigaStereoStream[streamIndex]))
                    state->hostResumeDm1AmigaStereoStream[streamIndex] = 0;
                else ok = 0;
            }
        }
        if (state->hostResumeCsbAmigaEndaStereoStream) {
            if (!state->csbAmigaEndaStereoStream ||
                SDL_ResumeAudioStreamDevice(
                    (SDL_AudioStream*)state->csbAmigaEndaStereoStream))
                state->hostResumeCsbAmigaEndaStereoStream = 0;
            else ok = 0;
        }
        for (int i = 0; i < 2; ++i) {
            if (state->hostResumeCsbAmigaRuntimeStereoStream[i]) {
                if (!state->csbAmigaRuntimeStereoStream[i] ||
                    SDL_ResumeAudioStreamDevice((SDL_AudioStream*)
                        state->csbAmigaRuntimeStereoStream[i]))
                    state->hostResumeCsbAmigaRuntimeStereoStream[i] = 0;
                else ok = 0;
            }
        }
        if (state->hostResumeSdlStream) {
            if (!state->sdlStream ||
                SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->sdlStream))
                state->hostResumeSdlStream = 0;
            else ok = 0;
        }
        if (state->hostResumeMusicStream) {
            if (!state->musicStream || !state->titleMusicEnabled ||
                SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->musicStream))
                state->hostResumeMusicStream = 0;
            else ok = 0;
        }
        if (state->hostResumeMovieStream) {
            if (!state->movieStream || SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->movieStream))
                state->hostResumeMovieStream = 0;
            else ok = 0;
        }
        if (state->hostResumeCddaStream) {
            if (!state->cddaStream || state->cddaPaused ||
                SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->cddaStream))
                state->hostResumeCddaStream = 0;
            else ok = 0;
        }
        if (ok) state->hostPaused = 0;
    }
#else
    state->hostPaused = paused;
#endif
    return ok;
}

int M11_Audio_PauseCdda(M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    if (!state || !state->cddaStream || !state->cddaPlaying ||
        state->cddaPaused) return 0;
    if (!SDL_PauseAudioStreamDevice((SDL_AudioStream*)state->cddaStream))
        return 0;
    state->cddaPaused = 1;
    return 1;
#else
    (void)state;
    return 0;
#endif
}

int M11_Audio_ResumeCdda(M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    if (!state || !state->cddaStream || !state->cddaPlaying ||
        !state->cddaPaused) return 0;
    if (!state->hostPaused &&
        !SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->cddaStream))
        return 0;
    if (state->hostPaused) state->hostResumeCddaStream = 1;
    state->cddaPaused = 0;
    return 1;
#else
    (void)state;
    return 0;
#endif
}

int M11_Audio_CddaSounding(const M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    if (!state || !state->cddaStream || !state->cddaPlaying) return 0;
    if (state->cddaLoopPcm) return 1;
    return SDL_GetAudioStreamQueued((SDL_AudioStream*)state->cddaStream) > 0;
#else
    (void)state;
    return 0;
#endif
}

int M11_Audio_StopCdda(M11_AudioState* state)
{
#if M11_HAVE_SDL_AUDIO
    if (!state || !state->cddaStream) return 0;
    if (state->cddaPaused && !state->hostPaused) {
        (void)SDL_ResumeAudioStreamDevice((SDL_AudioStream*)state->cddaStream);
    }
    if (!SDL_LockAudioStream((SDL_AudioStream*)state->cddaStream)) return 0;
    SDL_ClearAudioStream((SDL_AudioStream*)state->cddaStream);
    free(state->cddaLoopPcm);
    state->cddaLoopPcm = NULL;
    state->cddaLoopPcmSize = 0;
    state->cddaLoopCursor = 0;
    state->cddaLoopRefillCount = 0;
    SDL_UnlockAudioStream((SDL_AudioStream*)state->cddaStream);
    state->cddaPlaying = 0;
    state->cddaPaused = 0;
    if (state->hostPaused) state->hostResumeCddaStream = 1;
    return 1;
#else
    (void)state;
    return 0;
#endif
}

int M11_Audio_MixNexusSfx(M11_AudioState* state, void *nexus_audio) {
#if M11_HAVE_SDL_AUDIO
    Nexus_SoundEngine *eng = (Nexus_SoundEngine *)nexus_audio;
    int16_t mix_buf[1024];
    float float_buf[1024];
    int count;
    int i;
    int has_active;

    if (!state || !eng || !state->sdlStream) return 0;
    if (state->backend != M11_AUDIO_BACKEND_SDL3) return 0;
    if (!eng->sal_decode_ready) return 0;

    has_active = 0;
    for (i = 0; i < NEXUS_SOUND_MAX_VOICES; i++) {
        if (eng->voices[i].active) { has_active = 1; break; }
    }
    if (!has_active) return 0;

    count = nexus_sound_mix(eng, mix_buf, 1024);
    if (count <= 0) return 0;

    for (i = 0; i < count; i++) {
        float_buf[i] = (float)mix_buf[i] / 32768.0f;
    }

    SDL_PutAudioStreamData((SDL_AudioStream*)state->sdlStream,
                            float_buf,
                            count * (int)sizeof(float));
    return 1;
#else
    (void)state;
    (void)nexus_audio;
    return 0;
#endif
}
