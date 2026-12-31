#ifndef FIRESTAFF_NEXUS_V1_PLAY_SOUND_H
#define FIRESTAFF_NEXUS_V1_PLAY_SOUND_H

/* Sound effects of Dungeon Master Nexus: the sound files of a level
 * (SNDLEVnn.SAL with its list SNDLEVnn.MAP), the seven small tunes that can
 * play at once, and the sound chip (SCSP) they play on. */

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Nexus_V1_PlaySound Nexus_V1_PlaySound;

enum { NEXUS_V1_PLAY_SOUND_RATE = 44100, NEXUS_V1_PLAY_SOUND_TUNES = 7 };

Nexus_V1_PlaySound *nexus_v1_play_sound_new(void);
void nexus_v1_play_sound_free(Nexus_V1_PlaySound *sound);

/* Takes a copy. 0 when the files do not fit together; the sound is then silent. */
int nexus_v1_play_sound_load(Nexus_V1_PlaySound *sound, const uint8_t *map, size_t map_size,
                             const uint8_t *bank, size_t bank_size);

/* Starts effect `number` of tune bank `bank`; volume 0 to 127. The answer is
 * the place it plays in, or -1. */
int nexus_v1_play_sound_start(Nexus_V1_PlaySound *sound, unsigned bank, unsigned number, unsigned volume);
/* -1 stops all. */
void nexus_v1_play_sound_stop(Nexus_V1_PlaySound *sound, int tune);

/* Adds `frames` pairs (left, right) at 44100 Hz. */
void nexus_v1_play_sound_mix(Nexus_V1_PlaySound *sound, int32_t *out, size_t frames);

#ifdef __cplusplus
}
#endif

#endif
