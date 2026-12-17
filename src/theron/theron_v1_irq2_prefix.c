#include "theron_v1_irq2_prefix.h"

TheronV1Irq2PrefixRoute theron_v1_irq2_prefix_enter(TheronV1Irq2Cpu *cpu,
    uint8_t f5,uint8_t *stack,size_t size)
{
    if (!cpu || cpu->pc!=0xe736u || (cpu->p&0x20u) || !stack || size<256u)
        return THERON_IRQ2_PREFIX_INVALID;
    if (f5&1u) {
        cpu->pc=0xe733u;
        return THERON_IRQ2_PREFIX_INDIRECT;
    }
    uint8_t sp=cpu->sp;
    stack[sp--]=cpu->a;
    stack[sp--]=cpu->x;
    stack[sp--]=cpu->y;
    /* BSR pushes the address of its displacement byte, $E73D. */
    stack[sp--]=0xe7u;
    stack[sp--]=0x3du;
    cpu->sp=sp; cpu->pc=0xe742u;
    return THERON_IRQ2_PREFIX_CD_STATE;
}

int theron_v1_irq2_prefix_cd_state(TheronV1Irq2Cpu *cpu,
    uint8_t low,uint8_t high,uint8_t *f2)
{
    if (!cpu || cpu->pc!=0xe742u || (cpu->p&0x20u) || !f2) return 0;
    uint8_t merged=(uint8_t)((low&high)|*f2);
    *f2=merged;
    cpu->a=merged;
    cpu->p=(uint8_t)((cpu->p&~0x82u)|(merged&0x80u)|(merged?0u:2u));
    cpu->pc=(merged&4u)?0xe74fu:0xe7b3u;
    return 1;
}
