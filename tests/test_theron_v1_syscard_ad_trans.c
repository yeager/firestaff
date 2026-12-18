#include "theron_v1_syscard_ad_trans.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Instruction-boundary fixture for the authenticated $36BC call. The live
 * frontend tests separately exercise actual CD sectors and ADPCM DMA. */
static uint8_t ram[8192], cd[32*8192], backup[2048], io[8192];
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if (a<0x1ff800u || a>=0x200000u) return false;
    *v=io[a-0x1ff800u]; return true;
}
static bool wr(void *ctx,uint32_t a,uint8_t v)
{
    (void)ctx;
    if (a<0x1ff800u || a>=0x200000u) return false;
    io[a-0x1ff800u]=v; return true;
}
static void setup(TheronV1SceneColdMappedBus *b)
{
    memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(io,0,sizeof io);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,rd,wr,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x79,0x7a,0x7b,0};
    assert(theron_v1_scene_cold_bus_bind(b,&storage,mpr,false));
    /* Original game JSR $E033 and the saved caller frames. */
    ram[0x16bc]=0x20; ram[0x16bd]=0x33; ram[0x16be]=0xe0;
    const uint8_t stack[]={0xbe,0x36,0x41,0x31,0x80,0x04,0x17,0x31,
        0x64,0x4f,0xb1,0x49};
    memcpy(ram+0x1ec,stack,sizeof stack);
    ram[0xf8]=5; ram[0xfa]=0; ram[0xfb]=0x20;
    ram[0xfc]=0x12; ram[0xfd]=0x34; ram[0xfe]=0x56;
}
static void run(void)
{
    TheronV1SceneColdMappedBus b; setup(&b);
    TheronV1ColdCpu c={.pc=0xe033,.sp=0xeb,.p=0,.a=0x20,.x=0,.y=4};
    TheronV1ColdCpu old=c; unsigned n=0;
    ram[0x1ec]^=1;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_INVALID);
    assert(!memcmp(&c,&old,sizeof c)); ram[0x1ec]^=1;
    for (unsigned i=0;i<1000 && c.pc!=0xe900;i++) {
        assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
        assert(n && n<=8);
    }
    assert(c.pc==0xe900 && ram[0x224c - 0x2000]==8);
    assert(ram[0x224d - 0x2000]==0x12 && ram[0x224e - 0x2000]==0x34 &&
        ram[0x224f - 0x2000]==0x56 && ram[0x2250 - 0x2000]==5);
    assert(io[8]==0 && io[9]==0x20);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    /* Observe the actual DMA flag and poll without manufacturing a reply. */
    c.pc=0xf3cb; c.sp=0xeb;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP && io[11]==2);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP && c.pc==0xf3d6);
    c.pc=0xf3e3; c.a=0;
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_STEP);
    assert(theron_v1_syscard_ad_trans_step(&b,&c,&n)==THERON_AD_TRANS_RETURN);
    assert(c.pc==0x36bf && c.sp==0xed);
    setup(&b); io[11]=1;
    c=(TheronV1ColdCpu){.pc=0xe033,.sp=0xeb};
    for (unsigned i=0;i<8;i++) {
        TheronV1AdTransResult r=theron_v1_syscard_ad_trans_step(&b,&c,&n);
        if (r==THERON_AD_TRANS_RETURN) break;
        assert(r==THERON_AD_TRANS_STEP);
    }
    assert(c.pc==0x36bf && c.a==4);
}
int main(void) { run(); puts("AD_TRANS source boundaries passed"); }
