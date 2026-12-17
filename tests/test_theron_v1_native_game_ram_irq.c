#include "theron_v1_native_game_ram_irq.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,unsigned sector)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1GameRamIrqSource source;
    assert(theron_v1_native_game_ram_irq_source(track,(size_t)len,md5,&source));
    assert(!theron_v1_native_game_ram_irq_source(track,(size_t)len,"invalid",&source));
    assert(theron_v1_native_game_ram_irq_source(track,(size_t)len,md5,&source));
    assert((size_t)len>=((size_t)sector+1u)*2352u);
    uint8_t ram[8192]={0},backup[2048]={0};
    uint8_t *cd=calloc(1,THERON_COLD_BUS_CD_BYTES); assert(cd);
    memcpy(ram+0x1800,track+(size_t)sector*2352u+16u,2048);
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,THERON_COLD_BUS_CD_BYTES,
        backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x85,0x86,0};
    TheronV1SceneColdHost host={.bound=true,.cpu={.pc=0x3b36,.sp=0xf6,
        .p=0x14,.a=1,.x=3,.y=2}};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false));
    /* Hardware IRQ frame below the source's saved registers. */
    ram[0x1f7]=0x10; ram[0x1f8]=0x3e; ram[0x1f9]=0x38;
    uint8_t low=ram[0x1b31],high=ram[0x1b32];
    TheronV1GameRamIrq irq;
    assert(theron_v1_native_game_ram_irq_begin(&irq,&source,&host));
    unsigned cycles=0,steps=0,calls=0;
    for (;steps<50;steps++) {
        TheronV1GameRamIrqResult r=theron_v1_native_game_ram_irq_step(
            &irq,&host.bus,&host.cpu,&cycles);
        assert(r!=THERON_GAME_RAM_IRQ_INVALID && cycles);
        if (r==THERON_GAME_RAM_IRQ_CALL) {
            assert(host.cpu.pc==0x4943 && host.bus.mpr[2]==0x82 && cycles==7);
            assert(ram[0x100u+(uint8_t)(host.cpu.sp+1)]==0x46);
            assert(ram[0x100u+(uint8_t)(host.cpu.sp+2)]==0x3b);
            /* Only model the external callee's RTS contract. */
            host.cpu.sp++; uint8_t lo=ram[0x100u+host.cpu.sp];
            host.cpu.sp++; uint8_t hi=ram[0x100u+host.cpu.sp];
            host.cpu.pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u);
            ++calls;
        }
        if (r==THERON_GAME_RAM_IRQ_RETURN) break;
    }
    assert(steps<50 && calls==1 && host.cpu.pc==0x383e && host.cpu.sp==0xf9);
    assert(host.cpu.p==0x10 && host.cpu.a==1 && host.cpu.x==3 && host.cpu.y==2);
    assert(!memcmp(host.bus.mpr,mpr,8));
    assert(ram[0x1b31]==(uint8_t)(low+1u));
    assert(ram[0x1b32]==(uint8_t)(high+(low==255u)));
    ram[0x1b36]^=1; host.cpu.pc=0x3b36; host.cpu.p|=4;
    assert(!theron_v1_native_game_ram_irq_begin(&irq,&source,&host));
    free(cd); free(track);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) check(jp,THERON_TRACK02_MD5_JP_BIN,0x4c4);
    if (us) check(us,THERON_TRACK02_MD5_US_BIN,0x4c5);
    puts("PASS: authentic RAM IRQ prefix, call, counter and RTI");
    return 0;
}
