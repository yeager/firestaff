#include "theron_v1_syscard_cd_recovery.h"
#include "theron_v1_syscard_cd_finish.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct { uint8_t reset; unsigned writes; } Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{ if (port!=0x1ff804u) return false; *v=((Device *)ctx)->reset; return true; }
static bool write_port(void *ctx,uint32_t port,uint8_t v)
{
    if (port!=0x1ff804u) return false;
    Device *d=ctx; d->reset=v; ++d->writes; return true;
}
static void setup(TheronV1SceneColdMappedBus *b,Device *d)
{
    memset(ram,0,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,read_port,write_port,d};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    ram[0x1fa]=0xcf; ram[0x1fb]=0x40; ram[0x1fc]=0x6b; ram[0x1fd]=0x40;
}
int main(void)
{
    Device d={.reset=0xff}; TheronV1SceneColdMappedBus b; setup(&b,&d);
    ram[0x1f8]=0x61; ram[0x1f9]=0xec; ram[0x29b]=1;
    TheronV1ColdCpu c={.pc=0xe9ca,.sp=0xf7}; unsigned n=0;
    TheronV1CdRecoveryResult r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<2000 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_RESUME && c.pc==0xec62 && c.a==6 &&
        c.sp==0xf9 && ram[0x29b]==0 && d.writes==2 && !(d.reset&2));
    c=(TheronV1ColdCpu){.pc=0xec66,.sp=0xf9,.a=6}; r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<16 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_RESUME && c.pc==0xec6b && (c.p&1));
    for (unsigned i=0;i<8;i++) ram[0x260+i]=(uint8_t)(i+0x40);
    c=(TheronV1ColdCpu){.pc=0xec66,.sp=0xf9,.a=3,.x=0x44}; r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<128 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_BOUNDARY && c.pc==0xec0b && c.x==0x44);
    assert(!memcmp(ram+0xf8,ram+0x260,8));
    c=(TheronV1ColdCpu){.pc=0xec66,.sp=0xf9,.a=2}; r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<16 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_BOUNDARY && c.pc==0xe213);
    /* $ECEB -> $E20B -> $ECEE, with the live descriptor caller chain. */
    setup(&b,&d);
    const uint8_t frames[]={0x42,0x38,0xf7,0x36,0x41,0x31};
    memcpy(ram+0x1fa,frames,sizeof frames);
    c=(TheronV1ColdCpu){.pc=0xeceb,.sp=0xf9,.a=6};
    assert(theron_v1_syscard_cd_finish_step(&b,&c,&n)==THERON_CD_FINISH_BOUNDARY);
    r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<16 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_RESUME && c.pc==0xecee && (c.p&1) && c.sp==0xf9);
    assert(theron_v1_syscard_cd_finish_step(&b,&c,&n)==THERON_CD_FINISH_STEP);
    assert(c.pc==0xecf0 && n==2);
    assert(theron_v1_syscard_cd_finish_step(&b,&c,&n)==THERON_CD_FINISH_RETURN);
    assert(c.pc==0x3843 && c.sp==0xfb && c.a==6);
    setup(&b,&d);
    memcpy(ram+0x1fa,frames,sizeof frames);
    for (unsigned i=0;i<8;i++) ram[0x260+i]=(uint8_t)(0x40+i);
    c=(TheronV1ColdCpu){.pc=0xeceb,.sp=0xf9,.a=3};
    r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<16 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_RESUME && c.pc==0xecee && !(c.p&1));
    assert(theron_v1_syscard_cd_finish_step(&b,&c,&n)==THERON_CD_FINISH_STEP);
    assert(c.pc==0xecf1 && n==4);
    assert(theron_v1_syscard_cd_finish_step(&b,&c,&n)==THERON_CD_FINISH_BOUNDARY);
    r=THERON_CD_RECOVERY_STEP;
    for (unsigned i=0;i<128 && r==THERON_CD_RECOVERY_STEP;i++)
        r=theron_v1_syscard_cd_recovery_step(&b,&c,&n);
    assert(r==THERON_CD_RECOVERY_BOUNDARY && c.pc==0xec0b && c.sp==0xf9);
    assert(!memcmp(ram+0xf8,ram+0x260,8));
    c=(TheronV1ColdCpu){.pc=0xe20b,.sp=0xf7,.a=6};
    ram[0x1f8]=0xed; ram[0x1f9]=0xec; ram[0x1fd]^=1;
    assert(theron_v1_syscard_cd_recovery_step(&b,&c,&n)==THERON_CD_RECOVERY_INVALID);
    puts("CD recovery source branches passed");
}
