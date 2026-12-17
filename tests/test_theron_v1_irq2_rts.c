#include "theron_v1_irq2_rts.h"
#include "theron_v1_irq2_clear.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    uint8_t stack[256]={0};
    for (unsigned sp=0;sp<256;sp++) {
        TheronV1Irq2Cpu cpu={.pc=0xe736,.a=0x81,.x=0x23,.y=0x45,
                            .sp=(uint8_t)sp,.p=0x09};
        assert(theron_v1_irq2_prefix_enter(&cpu,0,stack,sizeof stack)==THERON_IRQ2_PREFIX_CD_STATE);
        uint8_t f2=0;
        assert(theron_v1_irq2_prefix_cd_state(&cpu,0,0,&f2));
        assert(theron_v1_irq2_clear_continue(&cpu,f2));
        assert(cpu.pc==0xe866);
        TheronV1Irq2Cpu expected=cpu;
        expected.sp=(uint8_t)(expected.sp+2u); expected.pc=0xe73e;
        uint8_t saved[256]; memcpy(saved,stack,sizeof saved);
        assert(theron_v1_irq2_clear_rts(&cpu,stack,sizeof stack));
        assert(cpu.pc==expected.pc && cpu.sp==expected.sp && cpu.a==expected.a &&
               cpu.x==expected.x && cpu.y==expected.y && cpu.p==expected.p);
        assert(!memcmp(saved,stack,sizeof saved));
    }
    TheronV1Irq2Cpu cpu={.pc=0xe866,.sp=0xff};
    stack[0]=0x3d; stack[1]=0;
    assert(!theron_v1_irq2_clear_rts(&cpu,stack,sizeof stack));
    assert(cpu.pc==0xe866 && cpu.sp==0xff);
    stack[1]=0xe7;
    assert(!theron_v1_irq2_clear_rts(&cpu,stack,255));
    assert(cpu.pc==0xe866 && cpu.sp==0xff);
    puts("PASS: IRQ2 RTS caller and stack");
}
