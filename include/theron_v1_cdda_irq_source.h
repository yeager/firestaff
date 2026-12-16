#ifndef THERON_V1_CDDA_IRQ_SOURCE_H
#define THERON_V1_CDDA_IRQ_SOURCE_H

#include "theron_v1_cdda_schedule_source.h"

/* One source IRQ invocation. Initialize to zero. Nested invocations need
 * separate instances. The caller owns hardware status and source work. */
typedef struct {
    uint8_t stage;
} Theron_V1_CddaIrq;

typedef enum {
    THERON_V1_CDDA_IRQ_INVALID = -1,
    THERON_V1_CDDA_IRQ_BUSY = 0,
    THERON_V1_CDDA_IRQ_DISPLAY = 1
} Theron_V1_CddaIrqRoute;

/* At the VDC status read, skip raster status or decrement the CDDA
 * delays. False leaves the IRQ inactive. */
bool theron_v1_source_cdda_irq_begin(Theron_V1_CddaIrq *irq,
    Theron_V1_CddaSequence *sequence, uint8_t vdc_status);

/* At $42E0 (US $42E3), read the shared $08 byte after the countdown.
 * Both routes continue to the joypad call and frame increment. */
Theron_V1_CddaIrqRoute theron_v1_source_cdda_irq_route(
    Theron_V1_CddaIrq *irq, uint8_t zp08);

/* At $4349 (US $434C), after the joypad call returns, increment the
 * $28B7 byte with 8-bit wrap. Completes this IRQ invocation. */
bool theron_v1_source_cdda_irq_finish(Theron_V1_CddaIrq *irq,
                                          uint8_t *frame_counter);

#endif
