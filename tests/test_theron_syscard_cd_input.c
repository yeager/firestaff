#include "theron_v1_syscard_cd_input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
typedef struct { uint8_t status; unsigned bytes; bool reject; } Device;
static bool read_port(void *ctx,uint32_t port,uint8_t *v)
{
    Device *d=ctx;
    if (port==0x1ff800u) *v=d->status;
    else if (port==0x1ff808u && !d->reject) *v=(uint8_t)(d->bytes++ ^ 0x5a);
    else return false;
    return true;
}
static void setup(TheronV1SceneColdMappedBus *b,Device *d,bool nested)
{
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,read_port,NULL,d};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
    ram[0xf8]=0; ram[0xf9]=1; ram[0xfa]=0; ram[0xfb]=0x40;
}
static void run(void)
{
    Device d={.status=0xc8}; TheronV1SceneColdMappedBus b;
    setup(&b,&d,true);
    TheronV1ColdCpu c={.pc=0xec51,.sp=0xf9,.a=0xc8,.y=0x75};
    unsigned n=0;
    TheronV1CdInputResult r=THERON_CD_INPUT_STEP;
    for (unsigned i=0;i<20000 && r==THERON_CD_INPUT_STEP;i++) {
        r=theron_v1_syscard_cd_input_step(&b,&c,&n);
        if (r==THERON_CD_INPUT_STEP) assert(n>=2 && n<=8);
    }
    assert(r==THERON_CD_INPUT_BOUNDARY && c.pc==0xec5c && c.sp==0xf9);
    assert(d.bytes==256 && ram[0xf8]==0 && ram[0xf9]==0 && ram[0xfb]==0x40);
    for (unsigned i=0;i<256;i++) assert(cd[24u*8192u+i]==(uint8_t)(i^0x5a));
    setup(&b,&d,false); d.status=0xd8; d.bytes=0;
    c=(TheronV1ColdCpu){.pc=0xec51,.sp=0xf9,.a=0xc8};
    r=THERON_CD_INPUT_STEP;
    for (unsigned i=0;i<64 && r==THERON_CD_INPUT_STEP;i++)
        r=theron_v1_syscard_cd_input_step(&b,&c,&n);
    assert(r==THERON_CD_INPUT_BOUNDARY && c.pc==0xec5f && c.a==0xd8 && !d.bytes);
    setup(&b,&d,false); d.status=0xc8; d.reject=true;
    c=(TheronV1ColdCpu){.pc=0xea99,.sp=0xf7};
    ram[0x1f8]=0x57; ram[0x1f9]=0xec;
    TheronV1ColdCpu before=c;
    assert(theron_v1_syscard_cd_input_step(&b,&c,&n)==THERON_CD_INPUT_INVALID);
    assert(!memcmp(&c,&before,sizeof c));
}
int main(void) { run(); puts("CD input source transfer passed"); }
