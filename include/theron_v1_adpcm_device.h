#ifndef THERON_V1_ADPCM_DEVICE_H
#define THERON_V1_ADPCM_DEVICE_H

#include "theron_v1_syscard_ad_play.h"
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#define THERON_V1_ADPCM_RAM_SIZE 65536u

/* A bounded logical ADPCM buffer and decoder. This is not a CD bus or a
 * cycle-exact register model. Initialize before use and keep on one thread. */
typedef struct {
    uint8_t ram[THERON_V1_ADPCM_RAM_SIZE];
    uint8_t valid[THERON_V1_ADPCM_RAM_SIZE / 8u];
    uint32_t position, end, begin;
    int16_t predictor;
    uint8_t step, byte_latch;
    bool low_nibble, busy, repeat, configured;
    Theron_V1_SyscardAdPlayRequest previous;
} Theron_V1_AdpcmDevice;

typedef enum {
    THERON_V1_ADPCM_OK,
    THERON_V1_ADPCM_INVALID,
    THERON_V1_ADPCM_BUSY,
    THERON_V1_ADPCM_NO_PARAMETERS,
    THERON_V1_ADPCM_UNLOADED
} Theron_V1_AdpcmResult;

typedef struct {
    bool busy;
    uint32_t bytes_remaining;
    bool low_nibble_pending;
    uint8_t rate;
} Theron_V1_AdpcmStatus;

void theron_v1_adpcm_init(Theron_V1_AdpcmDevice *device);
/* Transfer timing and source authentication belong to the caller. Writes
 * and reads reject wrapping ranges. Reads reject bytes never written. */
bool theron_v1_adpcm_write(Theron_V1_AdpcmDevice *device, uint32_t address,
    const uint8_t *bytes, size_t count);
bool theron_v1_adpcm_read(const Theron_V1_AdpcmDevice *device, uint32_t address,
    uint8_t *bytes, size_t count);
Theron_V1_AdpcmResult theron_v1_adpcm_play(Theron_V1_AdpcmDevice *device,
    const Theron_V1_SyscardAdPlayRequest *request);
void theron_v1_adpcm_stop(Theron_V1_AdpcmDevice *device);
Theron_V1_AdpcmStatus theron_v1_adpcm_status(const Theron_V1_AdpcmDevice *device);
/* Decode one supplied nibble using the same persistent predictor.
 * Used by the timed register bus as well as the logical playback device. */
bool theron_v1_adpcm_decode_nibble(Theron_V1_AdpcmDevice *,uint8_t,int16_t *);
/* Advance exactly one 4-bit sample clock. Output is the signed 12-bit
 * predictor, before DAC quantization and host mixing. Returns false when
 * idle. The caller owns clock generation and resampling. */
bool theron_v1_adpcm_clock(Theron_V1_AdpcmDevice *device, int16_t *sample);
#endif
