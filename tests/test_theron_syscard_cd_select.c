#include "theron_v1_syscard_cd_select.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct {
    uint8_t status, mask, written[8];
    uint32_t ports[8];
    unsigned reads,writes;
    bool reject;
} Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{
    Device *d=ctx; ++d->reads;
    if (port==0x1ff800u) *v=d->status;
    else if (port==0x1ff802u) *v=d->mask;
    else return false;
    return true;
}
static bool write_port(void *ctx,uint32_t port,uint8_t v)
{
    Device *d=ctx;
    if (d->reject || d->writes>=8) return false;
    d->ports[d->writes]=port; d->written[d->writes++]=v; return true;
}
static void setup(TheronV1SceneColdMappedBus *b,Device *d,bool nested)
{
    memset(ram,0,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,read_port,write_port,d};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    ram[0x1f8]=0x50; ram[0x1f9]=0xec;
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
}
static void run(void)
{
    Device d={.status=0x40,.mask=0xff};
    TheronV1SceneColdMappedBus b; setup(&b,&d,false);
    TheronV1ColdCpu c={.pc=0xe913,.sp=0xf7}, saved=c;
    unsigned cycles=0;
    ram[0x1f8]^=1;
    assert(theron_v1_syscard_cd_select_step(&b,&c,&cycles)==THERON_CD_SELECT_INVALID);
    assert(!memcmp(&c,&saved,sizeof c) && !d.reads); ram[0x1f8]^=1;
    TheronV1CdSelectResult r=THERON_CD_SELECT_STEP;
    uint64_t ticks=0;
    for (unsigned i=0;i<100000 && r==THERON_CD_SELECT_STEP;i++) {
        r=theron_v1_syscard_cd_select_step(&b,&c,&cycles);
        if (r==THERON_CD_SELECT_STEP) { assert(cycles && cycles<=8); ticks+=cycles; }
    }
    assert(r==THERON_CD_SELECT_BOUNDARY && c.pc==0xe933 && ticks>100000);
    assert(d.writes==3 && d.ports[0]==0x1ff802 && d.written[0]==0x9f &&
        d.ports[1]==0x1ff800 && d.written[1]==0x60 &&
        d.ports[2]==0x1ff801 && d.written[2]==0xff);
    d=(Device){.status=0x98}; setup(&b,&d,true);
    c=(TheronV1ColdCpu){.pc=0xe95a,.sp=0xf7};
    r=THERON_CD_SELECT_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_SELECT_STEP;i++)
        r=theron_v1_syscard_cd_select_step(&b,&c,&cycles);
    assert(r==THERON_CD_SELECT_BOUNDARY && c.pc==0xe98a && ram[0x27a]==0x98);
    d=(Device){.status=0xd0}; setup(&b,&d,false); ram[0x24c]=8;
    c=(TheronV1ColdCpu){.pc=0xe95a,.sp=0xf7}; r=THERON_CD_SELECT_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_SELECT_STEP;i++)
        r=theron_v1_syscard_cd_select_step(&b,&c,&cycles);
    assert(r==THERON_CD_SELECT_BOUNDARY && c.pc==0xe985 && c.x==1 &&
        d.writes==1 && d.ports[0]==0x1ff801 && d.written[0]==8);
    d=(Device){.status=0}; setup(&b,&d,false);
    c=(TheronV1ColdCpu){.pc=0xe94f,.sp=0xf7,.x=1}; r=THERON_CD_SELECT_STEP;
    for (unsigned i=0;i<512 && r==THERON_CD_SELECT_STEP;i++)
        r=theron_v1_syscard_cd_select_step(&b,&c,&cycles);
    assert(r==THERON_CD_SELECT_BOUNDARY && c.pc==0xe908 && c.x==0 && !d.writes);
    d.reject=true; c=(TheronV1ColdCpu){.pc=0xe97e,.sp=0xf7,.a=8}; saved=c;
    assert(theron_v1_syscard_cd_select_step(&b,&c,&cycles)==THERON_CD_SELECT_INVALID);
    assert(!memcmp(&c,&saved,sizeof c));
}
int main(void) { run(); puts("CD selection source branches passed"); }
