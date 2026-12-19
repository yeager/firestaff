#ifndef THERON_V1_NATIVE_IRQ_HISTORY_H
#define THERON_V1_NATIVE_IRQ_HISTORY_H
#include <stdbool.h>
#include <stdint.h>
/* Clock debt and IRQ entry/exit can span host frames. Keep the P sampled
 * before the last guest instruction until another instruction executes.
 * RTI restores the interrupt mask immediately. */
static inline void theron_v1_native_irq_history_update(uint8_t *previous,
    uint8_t before,uint8_t after,bool debt,bool irq_before,bool irq_after)
{
    if (irq_before) {
        if (!irq_after) *previous=after;
    } else if (!debt && !irq_after) {
        *previous=before;
    }
}
#endif
