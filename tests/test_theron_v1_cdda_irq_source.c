#include "theron_v1_cdda_irq_source.h"

#include <assert.h>
#include <stddef.h>

int main(void) {
    for (unsigned int status = 0; status < 256; ++status)
        for (unsigned int busy = 0; busy < 256; ++busy) {
            Theron_V1_CddaIrq irq = {0};
            Theron_V1_CddaSequence sequence = {2, 1, 255};
            uint8_t frame = 255;
            bool began = theron_v1_source_cdda_irq_begin(&irq, &sequence,
                                                          (uint8_t)status);
            assert(began == !(status & 4));
            if (!began) {
                assert(sequence.poll_delay == 1 && sequence.fade_delay == 255);
                assert(theron_v1_source_cdda_irq_route(&irq, 0) == THERON_V1_CDDA_IRQ_INVALID);
                assert(!theron_v1_source_cdda_irq_finish(&irq, &frame) && frame == 255);
                continue;
            }
            assert(sequence.poll_delay == 0 && sequence.fade_delay == 254);
            assert(!theron_v1_source_cdda_irq_begin(&irq, &sequence, 0));
            assert(!theron_v1_source_cdda_irq_finish(&irq, &frame));
            assert(theron_v1_source_cdda_irq_route(&irq, (uint8_t)busy) ==
                   (busy ? THERON_V1_CDDA_IRQ_BUSY : THERON_V1_CDDA_IRQ_DISPLAY));
            assert(theron_v1_source_cdda_irq_route(&irq, 0) == THERON_V1_CDDA_IRQ_INVALID);
            assert(!theron_v1_source_cdda_irq_finish(&irq, NULL));
            assert(theron_v1_source_cdda_irq_finish(&irq, &frame) && frame == 0);
            assert(!theron_v1_source_cdda_irq_finish(&irq, &frame) && frame == 0);
        }
    return 0;
}
