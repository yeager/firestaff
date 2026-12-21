#ifndef FIRESTAFF_DM2_V1_AMIGA_MUSIC_H
#define FIRESTAFF_DM2_V1_AMIGA_MUSIC_H
#include <stddef.h>
#include <stdint.h>

typedef struct DM2_V1_AmigaMusic DM2_V1_AmigaMusic;

/* Decoder and SDL transport own their allocations. Input is copied during
 * admission; no original media is written to disk. */
DM2_V1_AmigaMusic *dm2_v1_amiga_music_create(void);
int dm2_v1_amiga_music_play(DM2_V1_AmigaMusic *music, const uint8_t *p41a,
                            size_t size, int track, int master, int volume,
                            int paused);
void dm2_v1_amiga_music_stop(DM2_V1_AmigaMusic *music);
void dm2_v1_amiga_music_destroy(DM2_V1_AmigaMusic *music);
void dm2_v1_amiga_music_set_paused(DM2_V1_AmigaMusic *music, int paused);
void dm2_v1_amiga_music_set_volume(DM2_V1_AmigaMusic *music, int master, int volume);
int dm2_v1_amiga_music_track(const DM2_V1_AmigaMusic *music);

/* Offline decoder for deterministic, device-independent verification.
 * Signed native-endian stereo 16-bit PCM at 44100 Hz. */
typedef struct DM2_V1_AmigaMusicDecoder DM2_V1_AmigaMusicDecoder;
DM2_V1_AmigaMusicDecoder *dm2_v1_amiga_music_decoder_open(
    const uint8_t *p41a, size_t size);
int dm2_v1_amiga_music_decoder_render(DM2_V1_AmigaMusicDecoder *decoder,
                                      void *pcm, size_t bytes);
void dm2_v1_amiga_music_decoder_close(DM2_V1_AmigaMusicDecoder *decoder);
#endif
