#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_context.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t ram[8192],cd[32*8192],backup[2048];
static void run(bool nested)
{
    memset(ram,0xa5,sizeof ram);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,
        sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus b;
    assert(theron_v1_scene_cold_bus_bind(&b,&storage,mpr,false));
    ram[0x1fa]=nested ? 0xf7 : 0xcf; ram[0x1fb]=nested ? 0xeb : 0x40;
    ram[0x1fc]=nested ? 0xa6 : 0x6b; ram[0x1fd]=0x40;
    for (unsigned i=0;i<8;i++) ram[0xf8+i]=(uint8_t)(0x30+i);
    TheronV1ColdCpu c={.pc=nested ? 0xec05 : 0xe009,.sp=0xf9,.a=0x5a,.x=0x44};
    unsigned n=0; TheronV1CdInitResult r=THERON_CD_INIT_STEP;
    for (unsigned i=0;i<256 && r==THERON_CD_INIT_STEP;i++) {
        r=theron_v1_syscard_cd_init_step(&b,&c,&n);
        if (r==THERON_CD_INIT_STEP) assert(n>=2 && n<=8);
    }
    assert(r==THERON_CD_INIT_READY && c.pc==0xf104 && c.sp==0xf7 &&
        c.a==8 && c.x==0x44 && !n);
    assert(ram[0x273]==0 && ram[0x24c]==8 && !memcmp(ram+0x260,ram+0xf8,8));
    for (unsigned i=1;i<10;i++) assert(ram[0x24c+i]==0);
    ram[0x1f8]^=1;
    assert(theron_v1_syscard_cd_init_step(&b,&c,&n)==THERON_CD_INIT_INVALID);
}
static void stage_banks(void)
{
    TheronV1SceneColdMappedBus b={0};
    b.mpr[2]=0x80; b.mpr[3]=0x68;
    assert(theron_v1_syscard_cd_stage_bank(&b));
    for (unsigned first=0x6c;first<=0x84;first+=4) {
        for (unsigned i=0;i<4;i++) b.mpr[3+i]=(uint8_t)(first+i);
        assert(theron_v1_syscard_cd_stage_bank(&b));
        b.mpr[5]^=1; assert(!theron_v1_syscard_cd_stage_bank(&b));
    }
    b.mpr[3]=0x88; b.mpr[4]=0x89; b.mpr[5]=0x8a; b.mpr[6]=0x8b;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
    b.mpr[3]=0x6d; b.mpr[4]=0x6e; b.mpr[5]=0x6f; b.mpr[6]=0x70;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
    b.mpr[2]=0x81; b.mpr[3]=0x6c;
    assert(!theron_v1_syscard_cd_stage_bank(&b));
}
int main(void) { stage_banks(); run(false); run(true); puts("CD initialization source passed"); }
