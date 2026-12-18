#ifndef THERON_V1_PSG_H
#define THERON_V1_PSG_H
#include <stdbool.h>
#include <stdint.h>

/* HuC6280 PSG state. Advance in PSG clocks (master clock / 6).
 * Register writes take effect at the caller's current clock boundary. */
typedef struct {
    uint16_t period;
    uint32_t timer;
    uint8_t phase, wave[32], write_index, control, balance, dda_sample;
    uint8_t noise_control, noise_out;
    uint32_t noise_timer, lfsr;
} TheronV1PsgChannel;
typedef struct {
    TheronV1PsgChannel channel[6];
    uint8_t selected, balance, lfo_frequency, lfo_control;
} TheronV1Psg;
void theron_v1_psg_init(TheronV1Psg *);
bool theron_v1_psg_write(TheronV1Psg *, uint16_t offset, uint8_t value);
void theron_v1_psg_advance(TheronV1Psg *, uint32_t clocks);
void theron_v1_psg_sample(const TheronV1Psg *, int16_t *left, int16_t *right);
#endif
