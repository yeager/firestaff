#include "theron_v1_irq2_clear.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
int main(void)
{
    for (unsigned f=0;f<256;++f) {
        TheronV1Irq2Cpu cpu={0xe742,0x12,0x34,0x56,0x78,0x0d};
        uint8_t f2=(uint8_t)f;
        /* Select $E7B3 through the preceding source-owned merge. */
        assert(theron_v1_irq2_prefix_cd_state(&cpu,0,0,&f2));
        if (f&4u) {
            assert(!theron_v1_irq2_clear_continue(&cpu,f2));
            assert(cpu.pc==0xe74f);
            continue;
        }
        assert(cpu.pc==0xe7b3);
        uint8_t p=cpu.p;
        assert(theron_v1_irq2_clear_continue(&cpu,f2));
        unsigned expected=(f&0x40u)?0xe7b6u:(f&0x20u)?0xe7c8u:
            (f&0x10u)?0xe830u:(f&8u)?0xe845u:0xe866u;
        assert(cpu.pc==expected && cpu.p==p && cpu.a==f &&
            cpu.x==0x34 && cpu.y==0x56 && cpu.sp==0x78);
        assert(!theron_v1_irq2_clear_continue(&cpu,f2));
    }
    puts("PASS: IRQ2 clear branch continuation"); return 0;
}
