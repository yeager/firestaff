#ifndef THERON_V1_ADPCM_SCHEDULE_H
#define THERON_V1_ADPCM_SCHEDULE_H
#include "theron_v1_syscard_adpcm_dispatch.h"

/* NTSC master clock = 236250000/11 Hz. */
#define THERON_V1_MASTER_HZ_NUM UINT64_C(236250000)
#define THERON_V1_MASTER_HZ_DEN UINT64_C(11)
#define THERON_V1_ADPCM_PENDING_MAX 4096u
#define THERON_V1_ADPCM_MIX_MAX 256u

/* Single-threaded frame debt, not a PCM buffer. Owns the resampler; the
 * caller owns the ADPCM device and must keep it alive while bound. */
struct TheronV1AdpcmDma;
typedef struct {
    TheronV1AdpcmHost host;
    uint64_t phase;
    uint32_t rate, pending;
    bool initialized;
    /* Optional borrowed native register player. Bound at master epoch zero.
     * Its owner must outlive the schedule or the schedule must be reset. */
    struct TheronV1AdpcmDma *clocked;
} TheronV1AdpcmSchedule;

/* Initialize a fresh schedule, or one whose pending frames were drained
 * and whose device was stopped. Rate is the host stereo frame rate. */
bool theron_v1_adpcm_schedule_init(TheronV1AdpcmSchedule *, uint32_t rate);
/* Advance at the NTSC master rate. Reject the entire interval on overflow
 * or insufficient queue capacity. No device clocks run until mixing. */
typedef enum {
    THERON_V1_ADPCM_ADVANCE_OK,
    THERON_V1_ADPCM_ADVANCE_INVALID,
    THERON_V1_ADPCM_ADVANCE_QUEUE_FULL,
    THERON_V1_ADPCM_ADVANCE_OVERFLOW
} TheronV1AdpcmAdvanceResult;
TheronV1AdpcmAdvanceResult theron_v1_adpcm_schedule_advance(
    TheronV1AdpcmSchedule *, uint64_t ticks);
/* Dispatch at a drained frame boundary. STAT may also be read while frames
 * are pending. False means invalid schedule or backpressure; the result is
 * assigned only on true. Device and register reads remain caller-owned. */
bool theron_v1_adpcm_schedule_dispatch(TheronV1AdpcmSchedule *, uint16_t vector,
    const uint8_t zp[8], Theron_V1_AdpcmDevice *device,
    const TheronV1AdpcmStatReads *, TheronV1AdpcmStatRegisters *,
    TheronV1AdDispatchResult *result);
/* Consume at most min(frames, MIX_MAX, pending) into an existing interleaved
 * S16 stereo mix. Idle frames are consumed without changing the mix.
 * Returns frames consumed, including silence. No SDL calls or wall clock. */
size_t theron_v1_adpcm_schedule_mix(TheronV1AdpcmSchedule *,
    int16_t *stereo, size_t frames);
#endif
