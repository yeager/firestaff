#include "theron_v1_stage3_brk.h"

bool theron_v1_stage3_brk_enter(TheronV1Stage3Cpu *cpu,
    const uint8_t *entry,size_t entry_size,uint8_t *stack_page,size_t stack_size,
    const uint8_t *vector,size_t vector_size)
{
    if (!cpu || cpu->pc!=0x3800u || !entry || entry_size<2u ||
        entry[0]!=0u || entry[1]!=0xffu || !stack_page || stack_size<256u ||
        !vector || vector_size<2u) return false;
    /* HuC6280 BRK consumes its signature byte. The pushed P has T clear
     * and B set; I is set and D cleared in the live status afterward. */
    uint16_t ret=(uint16_t)(cpu->pc+2u);
    uint8_t sp=cpu->sp, p=(uint8_t)(cpu->p&~0x20u);
    stack_page[sp--]=(uint8_t)(ret>>8u);
    stack_page[sp--]=(uint8_t)ret;
    stack_page[sp--]=(uint8_t)(p|0x10u);
    cpu->sp=sp;
    cpu->p=(uint8_t)((p&~0x08u)|0x04u);
    cpu->pc=(uint16_t)(vector[0]|((uint16_t)vector[1]<<8u));
    return true;
}
