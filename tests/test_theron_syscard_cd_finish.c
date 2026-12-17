#include "theron_v1_syscard_cd_finish.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct { unsigned status_reads,writes,data_reads; uint8_t mask; bool drain; } Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{
    Device *d=ctx;
    if (port==0x1ff808u && d->drain) { ++d->data_reads; *v=0; return true; }
    if (port==0x1ff800u && d->drain) {
        *v=d->status_reads++ ? 0xd8 : 0xc8; return true;
    }
    if (port==0x1ff800u) {
        static const uint8_t status[]={0xd8,0,0xf8,0,0};
        if (d->status_reads>=sizeof status) return false;
        *v=status[d->status_reads++];
    } else if (port==0x1ff801u) *v=0;
    else if (port==0x1ff802u) *v=d->mask;
    else return false;
    return true;
}
static bool write_port(void *ctx,uint32_t port,uint8_t v)
{
    Device *d=ctx;
    if (port!=0x1ff802u) return false;
    d->mask=v; ++d->writes; return true;
}
static void setup(TheronV1SceneColdMappedBus *b,Device *d,bool nested)
{
    memset(ram,0,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,read_port,write_port,d};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
}
static void run(bool nested)
{
    Device d={.mask=0}; TheronV1SceneColdMappedBus b; setup(&b,&d,nested);
    TheronV1ColdCpu c={.pc=0xec5f,.sp=0xf9,.a=0};
    unsigned n=0; TheronV1CdFinishResult r=THERON_CD_FINISH_STEP;
    for (unsigned i=0;i<256 && r==THERON_CD_FINISH_STEP;i++) {
        r=theron_v1_syscard_cd_finish_step(&b,&c,&n);
        if (r==THERON_CD_FINISH_STEP || r==THERON_CD_FINISH_RETURN) assert(n>=2 && n<=8);
    }
    assert(r==THERON_CD_FINISH_RETURN && c.pc==(nested ? 0xebf8 : 0x40d0) && c.sp==0xfb);
    assert(d.status_reads==5 && d.writes==4 && !(d.mask&0x80) && ram[0x27c]==0);
}
int main(void)
{
    run(false); run(true);
    Device drain={.drain=true}; TheronV1SceneColdMappedBus bus; setup(&bus,&drain,false);
    TheronV1ColdCpu out={.pc=0xec5c,.sp=0xf9}; unsigned cycles=0;
    for (unsigned i=0;i<40000 && out.pc!=0xec5f;i++)
        assert(theron_v1_syscard_cd_finish_step(&bus,&out,&cycles)==THERON_CD_FINISH_STEP);
    assert(out.pc==0xec5f && out.sp==0xf9 && drain.data_reads==2048);
    Device d={0}; TheronV1SceneColdMappedBus b; setup(&b,&d,false);
    ram[0x29b]=1;
    TheronV1ColdCpu c={.pc=0xec5f,.sp=0xf9}; unsigned n=0;
    TheronV1CdFinishResult r=THERON_CD_FINISH_STEP;
    for (unsigned i=0;i<8 && r==THERON_CD_FINISH_STEP;i++)
        r=theron_v1_syscard_cd_finish_step(&b,&c,&n);
    assert(r==THERON_CD_FINISH_BOUNDARY && c.pc==0xe9ca);
    puts("CD completion source branches passed");
}
