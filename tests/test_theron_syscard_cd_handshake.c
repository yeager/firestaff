#include "theron_v1_syscard_cd_handshake.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct { uint8_t status,mask; unsigned writes; bool reject; } Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{
    Device *d=ctx;
    if (port==0x1ff800u) *v=d->status;
    else if (port==0x1ff802u) *v=d->mask;
    else return false;
    return true;
}
static bool write_port(void *ctx,uint32_t port,uint8_t v)
{
    Device *d=ctx;
    if (d->reject || port!=0x1ff802u) return false;
    d->mask=v; ++d->writes; return true;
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
    Device d={.status=0,.mask=0xff};
    TheronV1SceneColdMappedBus b; setup(&b,&d,false);
    TheronV1ColdCpu c={.pc=0xe933,.sp=0xf7};
    unsigned n=0;
    for (unsigned i=0;i<32 && c.pc!=0xea29;i++)
        assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP);
    assert(c.pc==0xea29 && d.mask==0xff && d.writes==1);
    d.status=0x40;
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP && n==8);
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP && c.pc==0xea29);
    d.status=0;
    TheronV1CdHandshakeResult r=THERON_CD_HANDSHAKE_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_HANDSHAKE_STEP;i++)
        r=theron_v1_syscard_cd_handshake_step(&b,&c,&n);
    assert(r==THERON_CD_HANDSHAKE_BOUNDARY && c.pc==0xe936 && c.sp==0xf7 &&
        d.writes==2 && !(d.mask&0x80));
    setup(&b,&d,true); c=(TheronV1ColdCpu){.pc=0xe985,.sp=0xf7};
    r=THERON_CD_HANDSHAKE_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_HANDSHAKE_STEP;i++)
        r=theron_v1_syscard_cd_handshake_step(&b,&c,&n);
    assert(r==THERON_CD_HANDSHAKE_BOUNDARY && c.pc==0xe95e);
    setup(&b,&d,false); ram[0x2a4]=1;
    c=(TheronV1ColdCpu){.pc=0xe98a,.sp=0xf7}; r=THERON_CD_HANDSHAKE_STEP;
    for (unsigned i=0;i<32 && r==THERON_CD_HANDSHAKE_STEP;i++)
        r=theron_v1_syscard_cd_handshake_step(&b,&c,&n);
    assert(r==THERON_CD_HANDSHAKE_BOUNDARY && c.pc==0xec51 && c.sp==0xf9);
    /* The loaded $383E caller retains both real JSR return frames. */
    setup(&b,&d,false);
    ram[0x1fb]=0x42; ram[0x1fc]=0x38;
    ram[0x1fd]=0x40; ram[0x1fe]=0x48;
    c=(TheronV1ColdCpu){.pc=0xec51,.sp=0xfa};
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_BOUNDARY && !n);
    ram[0x1fe]=0x49;
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_INVALID);
    /* PCE Fast BIT #$40 takes N/V from the operand. */
    setup(&b,&d,false);
    c=(TheronV1ColdCpu){.pc=0xe9af,.sp=0xf7,.a=0x40,.p=0x83};
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP);
    assert(c.pc==0xe9b1 && n==2 && (c.p&0xc3u)==0x41u);
    c=(TheronV1ColdCpu){.pc=0xe9af,.sp=0xf7,.a=0,.p=0x81};
    assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP);
    assert((c.p&0xc3u)==0x43u);
    setup(&b,&d,false); d.status=0x40; ram[0x241]=1;
    c=(TheronV1ColdCpu){.pc=0xe98a,.sp=0xf7};
    for (unsigned i=0;i<64 && c.pc!=0xec51;i++)
        assert(theron_v1_syscard_cd_handshake_step(&b,&c,&n)==THERON_CD_HANDSHAKE_STEP);
    assert(c.pc==0xec51 && ram[0x27a]==0x40 && ram[0x29b]==0);
}
int main(void) { run(); puts("CD handshake source branches passed"); }
