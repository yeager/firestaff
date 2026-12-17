#include "theron_v1_track02.h"
#include "theron_v1_host_pad_irq.h"
#include "theron_v1_host_pad_port.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct {
    uint8_t mem[65536],first,second, writes[4], nw,nr;
    unsigned cycles;
} Bus;
static void adv(void *p,unsigned n) { ((Bus*)p)->cycles+=n; }
static TheronV1CpuIrqSample last(void *p,uint8_t flags)
{
    (void)flags; ((Bus*)p)->cycles++; return (TheronV1CpuIrqSample){0};
}
static uint8_t rd(void *p,uint16_t a)
{
    Bus *b=p;
    if (a==0x1000) { assert(b->nr<2); return b->nr++?b->second:b->first; }
    return b->mem[a];
}
static uint8_t peek(void *p,uint16_t a) { return ((Bus*)p)->mem[a]; }
static void wr(void *p,uint16_t a,uint8_t v)
{
    Bus *b=p;
    if (a==0x1000) { assert(b->nw<4); b->writes[b->nw++]=v; }
    else b->mem[a]=v;
}
static void exercise(const char *file,const char *md5,bool jp,bool iso)
{
    FILE *f=fopen(file,"rb"); assert(f); assert(!fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0); rewind(f);
    uint8_t *t=malloc((size_t)len); assert(t);
    assert(fread(t,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1HostPadSource s={0};
    assert(theron_v1_host_pad_source_read(t,(size_t)len,md5,&s));
    assert(s.ready && s.jp==jp);
    size_t u=(jp?0x81800u:0x82000u)+((jp?0x44b0u:0x44b6u)&8191u);
    size_t off=iso?u-(jp?224u:225u)*2048u:u/2048u*2352u+16u+u%2048u;
    for (unsigned i=0;i<256;i++) {
        Bus b={0}; b.first=(uint8_t)(0xa0u|(i>>4)); b.second=(uint8_t)(0x50u|(i&15u));
        uint16_t pc=jp?0x44b0u:0x44b6u,ret=jp?0x4348u:0x434bu;
        memcpy(b.mem+pc,t+off,55);
        /* Wrap stack through $21FF during PHA/PLA and RTS. */
        uint8_t sp=0xfe;
        b.mem[0x21ff]=(uint8_t)ret; b.mem[0x2100]=(uint8_t)(ret>>8);
        TheronV1SystemIrq1Cpu c={{pc,4,sp},0,0x32,0x54};
        TheronV1HostCpuIrqBus bus={&b,adv,rd,peek,wr,last};
        TheronV1HostPadResult out={0};
        uint8_t expected=(uint8_t)~((i>>4)*16u|(i&15u));
        TheronV1HostPadRoute route=theron_v1_host_pad_irq(&s,&c,&bus,&out);
        assert(route==(expected==15?THERON_HOST_PAD_RESET:THERON_HOST_PAD_RETURN));
        assert(out.first==b.first && out.second==b.second && out.latched==expected);
        assert(b.mem[0x28b8]==expected && b.nr==2 && b.nw==4);
        assert(!memcmp(b.writes,(uint8_t[]){1,3,1,0},4));
        assert(c.core.pc==(expected==15?0xe000u:(unsigned)ret+1u));
        assert(c.core.sp==(expected==15?sp:(uint8_t)(sp+2u)));
        assert(c.x==0x32 && c.y==0x54);
        if (!i) {
            unsigned cycles=b.cycles;
            b.mem[pc]^=1; c.core.pc=pc; c.core.sp=sp;
            assert(theron_v1_host_pad_irq(&s,&c,&bus,&out)==THERON_HOST_PAD_INVALID);
            assert(b.cycles==cycles);
            b.mem[pc]^=1; b.mem[0x21ff]^=1;
            assert(theron_v1_host_pad_irq(&s,&c,&bus,&out)==THERON_HOST_PAD_INVALID);
            assert(b.cycles==cycles);
        }
    }
    /* Execute the real pad routine through a host-held standard pad port.
     * The two reads arise from the source's selector writes. */
    for (unsigned held=0;held<256u;++held) {
        Bus b={0}; uint8_t mpr[8]={0xff};
        uint16_t pc=jp?0x44b0u:0x44b6u,ret=jp?0x4348u:0x434bu;
        memcpy(b.mem+pc,t+off,55);
        b.mem[0x21ff]=(uint8_t)ret; b.mem[0x2100]=(uint8_t)(ret>>8);
        TheronV1HostCpuIrqBus raw={&b,adv,rd,peek,wr,last},bus;
        TheronV1HostPadPort port;
        assert(theron_v1_host_pad_port_bind(&port,mpr,&raw,(uint8_t)held,&bus));
        TheronV1SystemIrq1Cpu c={{pc,4,0xfe},0,0x32,0x54};
        TheronV1HostPadResult result={0};
        TheronV1HostPadRoute route=theron_v1_host_pad_irq(&s,&c,&bus,&result);
        assert(result.first==(uint8_t)(0x30u|((~(held>>4))&15u)));
        assert(result.second==(uint8_t)(0x30u|((~held)&15u)));
        assert(result.latched==(uint8_t)held);
        assert(route==(held==15u?THERON_HOST_PAD_RESET:THERON_HOST_PAD_RETURN));
        assert(port.select==0 && port.index==0 && !b.nw && !b.nr);
        assert(b.mem[0x28b8]==held);
        /* Peeks do not advance the selector. An unmapped page delegates. */
        bus.write(bus.context,0x1000,1);
        assert(port.index==1 && bus.peek(bus.context,0x1000)==0x3f && port.index==1);
        mpr[0]=0;
        b.first=0x5a;
        assert(bus.read(bus.context,0x1000)==0x5a && b.nr==1);
    }
    {
        Bus b={0}; uint16_t pc=jp?0x42c6u:0x42c9u;
        memcpy(b.mem+pc,(uint8_t[]){0xfa,0x7a,0x68,0x40},4);
        uint8_t frame[]={0x12,0x34,0x56,0x24,0x78,0x9a};
        for (unsigned i=0;i<6;i++) b.mem[0x2100u|(uint8_t)(0xfeu+i+1u)]=frame[i];
        TheronV1SystemIrq1Cpu c={{pc,4,0xfe},0,0,0};
        TheronV1HostCpuIrqBus bus={&b,adv,rd,peek,wr,last};
        TheronV1CpuIrqSample sample={0};
        assert(theron_v1_host_game_irq_restore(&s,&c,&bus,&sample));
        assert(c.x==0x12 && c.y==0x34 && c.a==0x56);
        assert(c.core.pc==0x9a78 && c.core.p==0x24 && c.core.sp==4);
        assert(b.cycles==19);
    }
    free(t);
}
int main(int argc,char **argv)
{
    const char *paths[4];
    if (argc==5) {
        for (unsigned i=0;i<4;++i) paths[i]=argv[i+1];
    } else {
        paths[0]=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
        paths[1]=getenv("FIRESTAFF_THERON_TRACK02_RAW");
        paths[2]=getenv("FIRESTAFF_THERON_TRACK02_JP_ISO");
        paths[3]=getenv("FIRESTAFF_THERON_TRACK02_US_ISO");
    }
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN,
        THERON_TRACK02_MD5_JP_ISO,THERON_TRACK02_MD5_US_ISO};
    unsigned count=0;
    for (unsigned i=0;i<4;++i) if (paths[i]) {
        exercise(paths[i],ids[i],i==0 || i==2,i>=2);
        ++count;
    }
    if (!count) return 77;
    puts("PASS: authenticated pad IRQ and raster restore");
    return 0;
}
