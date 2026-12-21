/* DM2's Amiga CD.DAT maps select authenticated Player 4.1A modules.
 * libxmp-lite renders the depacked ProTracker stream. The SDL callback
 * exclusively owns playback advancement while the stream is open. */
#include "dm2_v1_amiga_music.h"
#include "dm2_v1_p41a.h"
#include "firestaff_audio_device.h"
#include <SDL3/SDL.h>
#include <xmp.h>
#include <limits.h>
#include <stdlib.h>

#define DM2_MOD_RATE 44100
struct DM2_V1_AmigaMusicDecoder { xmp_context context; };
struct DM2_V1_AmigaMusic {
    SDL_AudioStream *stream;
    DM2_V1_AmigaMusicDecoder *decoder;
    int track, paused;
};

DM2_V1_AmigaMusicDecoder *dm2_v1_amiga_music_decoder_open(
    const uint8_t *p41a, size_t size)
{
    uint8_t *mod = NULL;
    size_t mod_size = 0;
    DM2_V1_AmigaMusicDecoder *d;
    if (!dm2_v1_p41a_depack(p41a, size, &mod, &mod_size) ||
        mod_size > LONG_MAX) { free(mod); return NULL; }
    d = calloc(1, sizeof(*d));
    if (!d) { free(mod); return NULL; }
    d->context = xmp_create_context();
    if (!d->context) { free(mod); free(d); return NULL; }
    int loaded = xmp_load_module_from_memory(d->context, mod, (long)mod_size) == 0;
    free(mod); /* libxmp has loaded its own module and sample data. */
    if (!loaded || xmp_start_player(d->context, DM2_MOD_RATE, 0) != 0) {
        if (loaded) xmp_release_module(d->context);
        xmp_free_context(d->context);
        free(d);
        return NULL;
    }
    return d;
}

int dm2_v1_amiga_music_decoder_render(DM2_V1_AmigaMusicDecoder *d,
                                      void *pcm, size_t bytes)
{
    if (!d || !pcm || !bytes || bytes > INT_MAX || bytes % 4u) return 0;
    /* Zero means unlimited song loops, matching module playback. */
    return xmp_play_buffer(d->context, pcm, (int)bytes, 0) == 0;
}

void dm2_v1_amiga_music_decoder_close(DM2_V1_AmigaMusicDecoder *d)
{
    if (!d) return;
    xmp_end_player(d->context);
    xmp_release_module(d->context);
    xmp_free_context(d->context);
    free(d);
}

#if SDL_BYTEORDER == SDL_BIG_ENDIAN
#define DM2_MOD_SDL_FORMAT SDL_AUDIO_S16BE
#else
#define DM2_MOD_SDL_FORMAT SDL_AUDIO_S16LE
#endif
static void SDLCALL dm2_mod_feed(void *ctx, SDL_AudioStream *stream,
                                 int additional, int total)
{
    DM2_V1_AmigaMusic *m = ctx;
    int16_t pcm[2048];
    (void)total;
    while (m && m->decoder && additional >= 4) {
        int n = additional < (int)sizeof(pcm) ? additional : (int)sizeof(pcm);
        n -= n % 4;
        if (!dm2_v1_amiga_music_decoder_render(m->decoder, pcm, (size_t)n) ||
            !SDL_PutAudioStreamData(stream, pcm, n)) return;
        additional -= n;
    }
}

DM2_V1_AmigaMusic *dm2_v1_amiga_music_create(void)
{
    DM2_V1_AmigaMusic *m = calloc(1, sizeof(*m));
    if (m) m->track = -1;
    return m;
}
void dm2_v1_amiga_music_stop(DM2_V1_AmigaMusic *m)
{
    if (!m) return;
    /* Destroying the stream joins its callback before the decoder is freed. */
    if (m->stream) SDL_DestroyAudioStream(m->stream);
    m->stream = NULL;
    dm2_v1_amiga_music_decoder_close(m->decoder);
    m->decoder = NULL;
    m->track = -1;
}
void dm2_v1_amiga_music_destroy(DM2_V1_AmigaMusic *m)
{
    if (!m) return;
    dm2_v1_amiga_music_stop(m);
    free(m);
}
void dm2_v1_amiga_music_set_volume(DM2_V1_AmigaMusic *m, int master, int volume)
{
    if (!m || !m->stream) return;
    if (master < 0) master = 0;
    if (master > 128) master = 128;
    if (volume < 0) volume = 0;
    if (volume > 128) volume = 128;
    (void)SDL_SetAudioStreamGain(m->stream, (float)master * volume / 16384.0f);
}
void dm2_v1_amiga_music_set_paused(DM2_V1_AmigaMusic *m, int paused)
{
    if (!m) return;
    m->paused = !!paused;
    if (m->stream) {
        if (m->paused) (void)SDL_PauseAudioStreamDevice(m->stream);
        else (void)SDL_ResumeAudioStreamDevice(m->stream);
    }
}
int dm2_v1_amiga_music_track(const DM2_V1_AmigaMusic *m)
{
    return m ? m->track : -1;
}
int dm2_v1_amiga_music_play(DM2_V1_AmigaMusic *m, const uint8_t *p41a,
                            size_t size, int track, int master, int volume,
                            int paused)
{
    SDL_AudioSpec spec;
    if (!m || track < 0 || track >= 10) return 0;
    dm2_v1_amiga_music_stop(m);
    m->decoder = dm2_v1_amiga_music_decoder_open(p41a, size);
    if (!m->decoder || !Firestaff_AudioDevice_PreparePlayback()) goto fail;
    SDL_zero(spec);
    spec.format = DM2_MOD_SDL_FORMAT;
    spec.channels = 2;
    spec.freq = DM2_MOD_RATE;
    m->stream = SDL_OpenAudioDeviceStream(Firestaff_AudioDevice_ResolvePlayback(),
                                           &spec, dm2_mod_feed, m);
    if (!m->stream) goto fail;
    dm2_v1_amiga_music_set_volume(m, master, volume);
    m->paused = !!paused;
    if (!m->paused && !SDL_ResumeAudioStreamDevice(m->stream)) goto fail;
    m->track = track;
    return 1;
fail:
    dm2_v1_amiga_music_stop(m);
    return 0;
}
