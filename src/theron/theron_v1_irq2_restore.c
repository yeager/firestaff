#include "theron_v1_irq2_restore.h"

bool theron_v1_irq2_restore(TheronV1Irq2Cpu *cpu,const uint8_t *stack,
    size_t size)
{
    if (!cpu || cpu->pc!=0xe73eu || (cpu->p&0x20u) || !stack || size<256u)
        return false;
    uint8_t sp=cpu->sp;
    uint8_t y=stack[++sp], x=stack[++sp], a=stack[++sp];
    uint8_t p=stack[++sp], lo=stack[++sp], hi=stack[++sp];
    /* RTI replaces P, including N/Z set by the preceding pulls. Unlike
     * RTS, RTI loads the stacked PC without incrementing it. */
    cpu->y=y; cpu->x=x; cpu->a=a; cpu->p=p;
    cpu->pc=(uint16_t)(lo|((uint16_t)hi<<8)); cpu->sp=sp;
    return true;
}
