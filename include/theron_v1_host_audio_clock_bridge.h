#ifndef THERON_V1_HOST_AUDIO_CLOCK_BRIDGE_H
#define THERON_V1_HOST_AUDIO_CLOCK_BRIDGE_H
#include "theron_v1_host_line_clock.h"
#include "theron_v1_adpcm_schedule.h"

/* Single-threaded borrowed owners. Bind at a caller-established common
 * master-time boundary. Neither owner may be advanced or mutated from a
 * line callback. Do not copy or rebind while an advance is in progress. */
typedef struct {
    TheronV1HostLineClock *line;
    TheronV1AdpcmSchedule *audio;
    bool busy, faulted;
    /* Optional borrowed $180B latch. A pending CD DMA transfer requires
     * a timed ADPCM bus owner, which this bridge does not yet execute. */
    const uint8_t *adpcm_dma;
} TheronV1HostAudioClockBridge;

typedef enum {
    THERON_V1_CLOCK_BRIDGE_INVALID=-1,
    THERON_V1_CLOCK_BRIDGE_FAILED=-2,
    THERON_V1_CLOCK_BRIDGE_BACKPRESSURE=-3,
    THERON_V1_CLOCK_BRIDGE_OVERFLOW=-4,
    THERON_V1_CLOCK_BRIDGE_ADPCM_BOUNDARY=-5,
    THERON_V1_CLOCK_BRIDGE_ADVANCED=0,
    THERON_V1_CLOCK_BRIDGE_FRAME=1
} TheronV1HostAudioClockResult;

bool theron_v1_host_audio_clock_bind(TheronV1HostAudioClockBridge *,
    TheronV1HostLineClock *,TheronV1AdpcmSchedule *);
/* Advance both owners by the ticks actually consumed by the line clock,
 * including on FRAME or FAILED. Preflight audio capacity for the entire
 * requested interval, even if a frame wrap might shorten it. On backpressure
 * drain audio or retry with fewer ticks. consumed is always initialized.
 * A FAILED result can leave partial device progress; discard/rebuild both
 * owners. No audio mutation or bridge entry is permitted in line callbacks. */
TheronV1HostAudioClockResult theron_v1_host_audio_clock_advance(
    TheronV1HostAudioClockBridge *,uint64_t ticks,uint64_t boundary_budget,
    uint64_t *consumed);
/* Begin the next display frame without advancing audio or master time. */
bool theron_v1_host_audio_clock_next_frame(TheronV1HostAudioClockBridge *);
#endif
