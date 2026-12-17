#include "theron_v1_irq2_restore.h"
#include "theron_v1_irq2_rts.h"
#include "theron_v1_irq2_clear.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    for (unsigned sp=0;sp<256;sp++) for (unsigned p=0;p<256;p++) {
        uint8_t stack[256]={0}, saved[256];
        uint8_t s=(uint8_t)sp;
        stack[s--]=(uint8_t)p;       /* hardware frame: PC high, low, P */
        stack[s--]=(uint8_t)(p^0x80);
        stack[s--]=(uint8_t)(p^0x55);
        TheronV1Irq2Cpu cpu={.pc=0xe736,.a=0x81,.x=0x23,.y=0x45,.sp=s,.p=0x09};
        assert(theron_v1_irq2_prefix_enter(&cpu,0,stack,sizeof stack)==THERON_IRQ2_PREFIX_CD_STATE);
        uint8_t f2=0;
        assert(theron_v1_irq2_prefix_cd_state(&cpu,0,0,&f2));
        assert(theron_v1_irq2_clear_continue(&cpu,f2));
        assert(theron_v1_irq2_clear_rts(&cpu,stack,sizeof stack));
        memcpy(saved,stack,sizeof stack);
        assert(theron_v1_irq2_restore(&cpu,stack,sizeof stack));
        assert(cpu.a==0x81 && cpu.x==0x23 && cpu.y==0x45);
        assert(cpu.p==(uint8_t)(p^0x55));
        assert(cpu.pc==(uint16_t)((p<<8)|(p^0x80)));
        assert(cpu.sp==(uint8_t)sp && !memcmp(saved,stack,sizeof stack));
    }
    uint8_t stack[256]={0};
    TheronV1Irq2Cpu cpu={.pc=0xe73e,.sp=0xff,.p=0}, old=cpu;
    assert(!theron_v1_irq2_restore(&cpu,stack,255));
    assert(!memcmp(&cpu,&old,sizeof cpu));
    cpu.p=0x20; assert(!theron_v1_irq2_restore(&cpu,stack,sizeof stack));
    cpu.p=0; cpu.pc=0xe73f; assert(!theron_v1_irq2_restore(&cpu,stack,sizeof stack));
    puts("PASS: IRQ2 restore composed stack and RTI");
}
