#include "theron_v1_irq2_prefix.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    for (unsigned f5=0;f5<256;++f5) {
        TheronV1Irq2Cpu cpu={0xe736,0x12,0x34,0x56,1,0xcdu};
        uint8_t stack[256],saved[256]; memset(stack,0xa5,sizeof stack);
        memcpy(saved,stack,sizeof stack);
        assert(theron_v1_irq2_prefix_enter(&cpu,(uint8_t)f5,stack,255)==
            THERON_IRQ2_PREFIX_INVALID);
        assert(cpu.pc==0xe736 && cpu.sp==1 && !memcmp(stack,saved,sizeof stack));
        TheronV1Irq2PrefixRoute route=theron_v1_irq2_prefix_enter(&cpu,
            (uint8_t)f5,stack,sizeof stack);
        if (f5&1u) {
            assert(route==THERON_IRQ2_PREFIX_INDIRECT && cpu.pc==0xe733 && cpu.sp==1);
            assert(!memcmp(stack,saved,sizeof stack));
            continue;
        }
        assert(route==THERON_IRQ2_PREFIX_CD_STATE && cpu.pc==0xe742 && cpu.sp==0xfc);
        assert(stack[1]==0x12 && stack[0]==0x34 && stack[255]==0x56 &&
            stack[254]==0xe7 && stack[253]==0x3d);
        uint8_t f2=0x40;
        assert(theron_v1_irq2_prefix_cd_state(&cpu,0x87,0x85,&f2));
        assert(f2==0xc5 && cpu.a==0xc5 && cpu.pc==0xe74f && (cpu.p&0x82)==0x80);
    }
    for (unsigned n=0;n<256;++n) {
        TheronV1Irq2Cpu cpu={0xe742,0,0,0,0,0x4d};
        uint8_t f2=(uint8_t)n;
        assert(theron_v1_irq2_prefix_cd_state(&cpu,0,0xff,&f2));
        assert(cpu.pc==((n&4u)?0xe74fu:0xe7b3u));
        assert(cpu.a==n && f2==n);
        assert((cpu.p&0x82u)==((n&0x80u)|(n?0u:2u)));
        assert(!theron_v1_irq2_prefix_cd_state(&cpu,0,0,&f2));
    }
    puts("PASS: IRQ2 prefix branches and stack"); return 0;
}
