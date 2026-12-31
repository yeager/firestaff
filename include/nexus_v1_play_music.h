#ifndef FIRESTAFF_NEXUS_V1_PLAY_MUSIC_H
#define FIRESTAFF_NEXUS_V1_PLAY_MUSIC_H

/* The sound tracks of the Dungeon Master Nexus disc, read from the user's own
 * CUE sheet and its files. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Nexus_V1_PlayMusic Nexus_V1_PlayMusic;

/* path: a CUE sheet, the data track beside one, or a ZIP that holds both.
 * NULL when no track of sound is found. */
Nexus_V1_PlayMusic *nexus_v1_play_music_open(const char *path);
void nexus_v1_play_music_close(Nexus_V1_PlayMusic *music);
int nexus_v1_play_music_has(const Nexus_V1_PlayMusic *music, int track);

/* left, right: 0 silent to 7 full, steps of 6 dB. */
int nexus_v1_play_music_start(Nexus_V1_PlayMusic *music, int track, int left, int right, int again);
void nexus_v1_play_music_stop(Nexus_V1_PlayMusic *music, int fade);
void nexus_v1_play_music_pause(Nexus_V1_PlayMusic *music, int paused);
int nexus_v1_play_music_playing(const Nexus_V1_PlayMusic *music);

/* Adds `frames` pairs at 44100 Hz; gain 256 is full. */
void nexus_v1_play_music_mix(Nexus_V1_PlayMusic *music, int32_t *out, size_t frames, int gain);

#ifdef __cplusplus
}
#endif

#endif
