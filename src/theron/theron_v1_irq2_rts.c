#include "theron_v1_irq2_rts.h"

bool theron_v1_irq2_clear_rts(TheronV1Irq2Cpu *cpu,const uint8_t *stack,
    size_t size)
{
    if (!cpu || cpu->pc!=0xe866u || !stack || size<256u) return false;
    uint8_t lo=stack[(uint8_t)(cpu->sp+1u)];
    uint8_t hi=stack[(uint8_t)(cpu->sp+2u)];
    if (lo!=0x3du || hi!=0xe7u) return false;
    cpu->sp=(uint8_t)(cpu->sp+2u);
    cpu->pc=0xe73eu;
    return true;
}
