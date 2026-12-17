#include "theron_v1_host_cpu_irq.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t mem[65536];
    unsigned cycles,reads,writes;
    uint16_t read_addr[8],write_addr[8];
    unsigned read_time[8],write_time[8];
} Bus;

static void advance(void *ctx,unsigned n) { ((Bus *)ctx)->cycles+=n; }
static uint8_t read_bus(void *ctx,uint16_t addr)
{
    Bus *b=ctx;
    assert(b->reads<8);
    b->read_addr[b->reads]=addr; b->read_time[b->reads++]=b->cycles;
    return b->mem[addr];
}
static uint8_t peek(void *ctx,uint16_t addr) { return ((Bus *)ctx)->mem[addr]; }
static void write_bus(void *ctx,uint16_t addr,uint8_t v)
{
    Bus *b=ctx;
    assert(b->writes<8);
    b->write_addr[b->writes]=addr; b->write_time[b->writes++]=b->cycles;
    b->mem[addr]=v;
}
static TheronV1CpuIrqSample last_cycle(void *ctx,uint8_t p)
{
    advance(ctx,1);
    return (TheronV1CpuIrqSample){.previous_p=p,.mask_delay=3};
}
int main(void)
{
    Bus b={0};
    b.mem[0xfff8]=0x70; b.mem[0xfff9]=0xe8; b.mem[0xe741]=0x40;
    TheronV1HostCpuIrqBus bus={&b,advance,read_bus,peek,write_bus,last_cycle};
    Theron_V1_VdcDevice device;
    TheronV1VdcDisplayClock video={.device=&device,.irq_asserted=true};
    TheronV1SceneHostIrq host={.accepted=&video};
    for (unsigned sp=0;sp<256;sp++) for (unsigned p=0;p<256;p++) {
        if (p&4u) continue;
        b.cycles=b.reads=b.writes=0;
        TheronV1HostCpuIrq cpu={.pc=0x4567,.p=(uint8_t)p,.sp=(uint8_t)sp};
        TheronV1CpuIrqSample sample={0};
        assert(theron_v1_host_cpu_irq_enter(&host,&cpu,&bus,&sample));
        assert(b.cycles==8 && b.reads==4 && b.writes==3);
        assert(b.read_addr[0]==0x4567 && b.read_time[0]==1);
        assert(b.read_addr[1]==0x4568 && b.read_time[1]==2);
        assert(b.read_addr[2]==0xfff8 && b.read_time[2]==6);
        assert(b.read_addr[3]==0xfff9 && b.read_time[3]==7);
        for (unsigned i=0;i<3;i++) {
            assert(b.write_addr[i]==(0x2100u|(uint8_t)(sp-i)));
            assert(b.write_time[i]==3u+i);
        }
        assert(b.mem[0x2100u|sp]==0x45);
        assert(b.mem[0x2100u|(uint8_t)(sp-1u)]==0x67);
        assert(b.mem[0x2100u|(uint8_t)(sp-2u)]==(uint8_t)(p&~0x10u));
        assert(cpu.pc==0xe870 && cpu.sp==(uint8_t)(sp-3u));
        assert(cpu.p==(uint8_t)((p|4u)&~0x28u) && sample.previous_p==cpu.p);
        assert(host.accepted==&video);
        /* Caller has reached a verified RTI opcode with the same frame.
         * This test does not execute the intervening handler. */
        cpu.pc=0xe741; b.cycles=b.reads=b.writes=0;
        assert(theron_v1_host_cpu_rti(&cpu,&bus,&sample));
        assert(b.cycles==7 && b.reads==3 && !b.writes);
        assert(cpu.pc==0x4567 && cpu.sp==(uint8_t)sp && cpu.p==(uint8_t)(p&~0x10u));
        assert(sample.previous_p==cpu.p);
    }
    TheronV1HostCpuIrq cpu={.pc=0x1234,.p=0,.sp=0xff};
    TheronV1CpuIrqSample sample={0};
    b.cycles=0;
    assert(!theron_v1_host_cpu_rti(&cpu,&bus,&sample) && !b.cycles);
    host.accepted=NULL;
    assert(!theron_v1_host_cpu_irq_enter(&host,&cpu,&bus,&sample) && !b.cycles);
    puts("PASS: live mapped IRQ1 entry and RTI");
}
