#include "theron_v1_host_irq_tail.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { uint8_t mem[65536]; unsigned cycles,writes; } Bus;
static void adv(void *p,unsigned n) { ((Bus*)p)->cycles+=n; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{ (void)flags; ((Bus*)p)->cycles++; return (TheronV1CpuIrqSample){0}; }
static uint8_t rd(void *p,uint16_t a) { return ((Bus*)p)->mem[a]; }
static void wr(void *p,uint16_t a,uint8_t v)
{ Bus *b=p; b->writes++; b->mem[a]=v; }
static void exercise(const char *file,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(file,"rb"); assert(f); assert(!fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0); rewind(f);
    uint8_t *t=malloc((size_t)len); assert(t);
    assert(fread(t,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1HostIrqTailSource src={0};
    assert(theron_v1_host_irq_tail_source_read(t,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    uint16_t pc=jp?0x4349u:0x434cu, target=jp?0x4701u:0x4707u;
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned gate=0;gate<2;gate++) for (unsigned v=0;v<256;v++) {
        Bus b={0}; size_t u=base+(pc&8191u);
        size_t o=iso?u-(jp?224u:225u)*2048u:u/2048u*2352u+16u+u%2048u;
        memcpy(b.mem+pc,t+o,6); u=base+(target&8191u);
        o=iso?u-(jp?224u:225u)*2048u:u/2048u*2352u+16u+u%2048u;
        memcpy(b.mem+target,t+o,12);
        b.mem[0x28b7]=(uint8_t)v; b.mem[0x2922]=gate?0x80:0;
        b.mem[0x2927]=(uint8_t)v;
        TheronV1SceneClock clock={0}; clock.timer_28b7=(uint8_t)v; clock.irq.stage=2;
        TheronV1SceneSpriteIrq sprites={0};
        sprites.gate_2922=b.mem[0x2922]; sprites.partial_2927=(uint8_t)v;
        TheronV1SystemIrq1Cpu c={{pc,4,0},0x33,0x44,0x55};
        TheronV1HostCpuIrqBus bus={&b,adv,rd,rd,wr,last};
        TheronV1HostIrqTailRoute r=theron_v1_host_irq_tail(&src,&c,&bus,&clock,&sprites);
        assert(clock.irq.stage==0 && clock.timer_28b7==(uint8_t)(v+1u));
        assert(b.mem[0x28b7]==clock.timer_28b7);
        assert(c.a==b.mem[0x2922] && c.x==0x44 && c.y==0x55);
        if (gate) {
            assert(r==THERON_IRQ_TAIL_GATE_RETURN && c.core.pc==pc+6u && c.core.sp==0);
            assert(b.mem[0x2927]==(uint8_t)(v+1u) && sprites.partial_2927==(uint8_t)(v+1u));
            assert(b.cycles==35);
        } else {
            assert(r==THERON_IRQ_TAIL_JOYPAD_CONTINUE && c.core.pc==target+9u && c.core.sp==254);
            assert(b.mem[0x2100]==(uint8_t)((pc+5u)>>8) && b.mem[0x21ff]==(uint8_t)(pc+5u));
            assert(b.cycles==23);
        }
        unsigned cycles=b.cycles,writes=b.writes;
        c.core.pc=pc; clock.irq.stage=2; clock.timer_28b7^=1;
        assert(theron_v1_host_irq_tail(&src,&c,&bus,&clock,&sprites)==THERON_IRQ_TAIL_INVALID);
        assert(b.cycles==cycles && b.writes==writes);
    }
    free(t);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),getenv("FIRESTAFF_THERON_TRACK02_RAW"),
        getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if(paths[i]) {
        exercise(paths[i],ids[i],i<2,i==1 || i==3); ++count;
    }
    if (!count) return 77;
    puts("PASS: authenticated IRQ tail gate and timer");
    return 0;
}
