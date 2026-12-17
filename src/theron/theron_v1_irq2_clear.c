#include "theron_v1_irq2_clear.h"

bool theron_v1_irq2_clear_continue(TheronV1Irq2Cpu *cpu,uint8_t f2)
{
    if (!cpu || cpu->pc!=0xe7b3u || (cpu->p&0x20u)) return false;
    /* BBR6, BBR5, BBR4, BBR3. The first set bit falls through to
     * source-owned work, which is deliberately left to the caller. */
    cpu->pc=(f2&0x40u)?0xe7b6u:
            (f2&0x20u)?0xe7c8u:
            (f2&0x10u)?0xe830u:
            (f2&0x08u)?0xe845u:0xe866u;
    return true;
}
