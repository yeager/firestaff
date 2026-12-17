#ifndef THERON_V1_HUC_TIMER_H
#define THERON_V1_HUC_TIMER_H
#include <stdbool.h>
#include <stdint.h>

/* HuC6280 interval timer. Time is measured in PCE master oscillator ticks,
 * independent of the CPU speed setting. Keep this owner at a stable address. */
typedef struct {
    uint16_t divider;
    uint8_t load, value;
    bool enabled, reload_pending, irq_pending, initialized;
} TheronV1HucTimer;

void theron_v1_huc_timer_init(TheronV1HucTimer *);
bool theron_v1_huc_timer_advance(TheronV1HucTimer *, uint64_t master_ticks);
/* register_index is the low bit of the timer register address. */
bool theron_v1_huc_timer_read(const TheronV1HucTimer *, uint8_t register_index,
    uint8_t open_bus, uint8_t *value);
bool theron_v1_huc_timer_write(TheronV1HucTimer *, uint8_t register_index, uint8_t value);
bool theron_v1_huc_timer_pending(const TheronV1HucTimer *);
void theron_v1_huc_timer_ack(TheronV1HucTimer *);
#endif
