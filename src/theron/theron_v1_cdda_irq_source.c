#include "theron_v1_cdda_irq_source.h"

bool theron_v1_source_cdda_irq_begin(Theron_V1_CddaIrq *irq,
    Theron_V1_CddaSequence *sequence, uint8_t vdc_status) {
    if (!irq || !sequence || irq->stage) return false;
    if (!theron_v1_source_cdda_irq(sequence, vdc_status)) return false;
    irq->stage = 1;
    return true;
}

Theron_V1_CddaIrqRoute theron_v1_source_cdda_irq_route(
    Theron_V1_CddaIrq *irq, uint8_t zp08) {
    if (!irq || irq->stage != 1) return THERON_V1_CDDA_IRQ_INVALID;
    irq->stage = 2;
    return zp08 ? THERON_V1_CDDA_IRQ_BUSY : THERON_V1_CDDA_IRQ_DISPLAY;
}

bool theron_v1_source_cdda_irq_finish(Theron_V1_CddaIrq *irq,
                                          uint8_t *frame_counter) {
    if (!irq || irq->stage != 2 || !frame_counter) return false;
    ++*frame_counter;
    irq->stage = 0;
    return true;
}
