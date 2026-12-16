#include "theron_v1_syscard_audio_source.h"

Theron_V1_SyscardAudioCommand theron_v1_source_syscard_audio_command(
    uint16_t address) {
    switch (address) {
    case THERON_V1_AUDIO_CD_PLAY:
    case THERON_V1_AUDIO_CD_SEARCH:
    case THERON_V1_AUDIO_CD_PAUSE:
    case THERON_V1_AUDIO_CD_STAT:
    case THERON_V1_AUDIO_CD_SUBQ:
    case THERON_V1_AUDIO_CD_FADE:
    case THERON_V1_AUDIO_AD_RESET:
    case THERON_V1_AUDIO_AD_TRANS:
    case THERON_V1_AUDIO_AD_READ:
    case THERON_V1_AUDIO_AD_WRITE:
    case THERON_V1_AUDIO_AD_PLAY:
    case THERON_V1_AUDIO_AD_CPLAY:
    case THERON_V1_AUDIO_AD_STOP:
    case THERON_V1_AUDIO_AD_STAT:
        return (Theron_V1_SyscardAudioCommand)address;
    default:
        return THERON_V1_AUDIO_AUDIO_UNKNOWN;
    }
}

bool theron_v1_source_cdda_track_request(uint16_t vector, uint8_t bh,
                                          uint8_t al, uint8_t *track) {
    unsigned int tens = al >> 4u, units = al & 15u;
    if (!track || vector != THERON_V1_AUDIO_CD_PLAY || bh != 0x80u ||
        tens > 9u || units > 9u || al == 0u) return false;
    *track = (uint8_t)(tens * 10u + units);
    return true;
}
