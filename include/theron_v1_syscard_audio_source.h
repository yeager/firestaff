#ifndef THERON_V1_SYSCARD_AUDIO_SOURCE_H
#define THERON_V1_SYSCARD_AUDIO_SOURCE_H

#include <stdbool.h>
#include <stdint.h>

/* System Card jump-table addresses. These describe BIOS operations, not
 * gameplay sound IDs. */
typedef enum {
    THERON_V1_AUDIO_AUDIO_UNKNOWN = 0,
    THERON_V1_AUDIO_CD_PLAY = 0xe012,
    THERON_V1_AUDIO_CD_SEARCH = 0xe015,
    THERON_V1_AUDIO_CD_PAUSE = 0xe018,
    THERON_V1_AUDIO_CD_STAT = 0xe01b,
    THERON_V1_AUDIO_CD_SUBQ = 0xe01e,
    THERON_V1_AUDIO_CD_FADE = 0xe02d,
    THERON_V1_AUDIO_AD_RESET = 0xe030,
    THERON_V1_AUDIO_AD_TRANS = 0xe033,
    THERON_V1_AUDIO_AD_READ = 0xe036,
    THERON_V1_AUDIO_AD_WRITE = 0xe039,
    THERON_V1_AUDIO_AD_PLAY = 0xe03c,
    THERON_V1_AUDIO_AD_CPLAY = 0xe03f,
    THERON_V1_AUDIO_AD_STOP = 0xe042,
    THERON_V1_AUDIO_AD_STAT = 0xe045
} Theron_V1_SyscardAudioCommand;

Theron_V1_SyscardAudioCommand theron_v1_source_syscard_audio_command(
    uint16_t address);

/* Decode the observed CD_PLAY track mode (BH=$80, AL=BCD track).
 * Returns false for other vectors/modes, invalid BCD or track zero.
 * The caller still owns disc availability, timing and playback. */
bool theron_v1_source_cdda_track_request(uint16_t vector, uint8_t bh,
                                          uint8_t al, uint8_t *track);

#endif
