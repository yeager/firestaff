#include "theron_v1_syscard_cd_hw_prefix.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct {
    uint8_t status[2], values[2];
    uint32_t ports[2];
    unsigned reads,writes;
    bool reject;
} Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{
    Device *d=ctx;
    if (port!=0x1ff800u || d->reads>=2) return false;
    *v=d->status[d->reads++]; return true;
}
static bool write_port(void *ctx,uint32_t port,uint8_t v)
{
    Device *d=ctx;
    if (d->reject || d->writes>=2) return false;
    d->ports[d->writes]=port; d->values[d->writes++]=v; return true;
}
static void run(uint8_t first,uint8_t second,uint16_t target,bool nested)
{
    memset(ram,0,sizeof ram);
    Device d={.status={first,second}};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,read_port,write_port,&d};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0x1f8]=0x50; ram[0x1f9]=0xec;
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
    ram[0x2a4]=1; ram[0x29b]=0xff;
    TheronV1ColdCpu c={.pc=0xe900,.sp=0xf7}, saved=c;
    unsigned cycles=0;
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&c,&cycles)==THERON_CD_HW_PREFIX_STEP &&
        c.pc==0xe903 && cycles==5);
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&c,&cycles)==THERON_CD_HW_PREFIX_STEP &&
        c.pc==0xe900 && cycles==4 && !d.writes && !d.reads && ram[0x29b]==0xff);
    ram[0x2a4]=0;
    TheronV1CdHwPrefixResult r=THERON_CD_HW_PREFIX_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_HW_PREFIX_STEP;i++)
        r=theron_v1_syscard_cd_hw_prefix_step(&bus,&c,&cycles);
    assert(r==THERON_CD_HW_PREFIX_BOUNDARY && c.pc==target && !cycles && ram[0x29b]==0);
    assert(d.ports[0]==0x1ff801u && d.values[0]==0x81 && d.reads>=1);
    if (first&0x80u) assert(d.writes==1 && d.reads==1);
    else assert(d.writes==2 && d.ports[1]==0x1ff800u && d.values[1]==0x81 && d.reads==2);
    c=saved; ram[0x1f8]^=1;
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&c,&cycles)==THERON_CD_HW_PREFIX_INVALID);
    assert(!memcmp(&c,&saved,sizeof c)); ram[0x1f8]^=1;
    c.pc=0xe90a; c.a=0x81; saved=c; d.reject=true;
    assert(theron_v1_syscard_cd_hw_prefix_step(&bus,&c,&cycles)==THERON_CD_HW_PREFIX_INVALID);
    assert(!memcmp(&c,&saved,sizeof c));
}
int main(void)
{
    /* Scripted device status tests exercise branches and IO ordering only. */
    run(0x80,0,0xe913,false);
    run(0,0,0xe94f,true);
    run(0,0x40,0xe95a,false);
    puts("CD hardware prefix branches passed");
}
