#ifndef THERON_V1_ADPCM_HOST_H
#define THERON_V1_ADPCM_HOST_H
#include "theron_v1_adpcm_device.h"
#include <SDL3/SDL_audio.h>

/* Single-threaded host resampler. The device remains caller-owned.
 * Begin after every successful play, including reuse of the same rate.
 * Reset on stop, replacement or device destruction. */
typedef struct {
    Theron_V1_AdpcmDevice *device;
    uint32_t host_rate;
    uint64_t phase;
    int16_t sample;
    uint8_t rate;
    bool primed,active;
} TheronV1AdpcmHost;
bool theron_v1_adpcm_host_begin(TheronV1AdpcmHost *,Theron_V1_AdpcmDevice *,
    uint32_t host_rate);
void theron_v1_adpcm_host_reset(TheronV1AdpcmHost *);
/* Add mono ADPCM to an existing interleaved S16 stereo mix, saturating
 * each channel. Returns the number of frames contributed. Remaining
 * frames are untouched. The caller schedules host frames and playback. */
size_t theron_v1_adpcm_host_mix(TheronV1AdpcmHost *,int16_t *stereo,size_t frames);

#define THERON_ADPCM_HOST_QUEUE_FRAMES 256u
/* Queue at most 256 frames into a caller-owned SDL stream with native
 * S16 stereo input at host_rate. On SDL failure, consumed reports frames
 * already rendered; they cannot be replayed automatically. */
bool theron_v1_adpcm_host_queue(TheronV1AdpcmHost *,SDL_AudioStream *,
    size_t frames,size_t *consumed);
#endif
