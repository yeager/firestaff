#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "theron_v1_dungeon_handoff.h"
#include "theron_v1_native_loaded_entry.h"

static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
    ram[0x100u+(uint8_t)(sp+off+1u)]=(uint8_t)v;
    ram[0x100u+(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_track02_raw_bytes_match_md5(track,(size_t)len,md5));
    uint8_t *ram=calloc(8192,1),*cd=calloc(262144,1),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp ? 0x25f800u : 0x260000u;
    for (unsigned i=0;i<8192;i++) {
        size_t user=base+0x4000u+i,raw=user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=track[raw];
    }
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    /* Explicit constructed CPU/stack vector with the live foreground
       $58F7/$58CF frame observed in US. The instructions are original media. */
    TheronV1ColdCpu initial={.pc=0x52c8,.sp=0xdf,.a=0x56,.x=0,.y=0,.p=0};
    frame(ram,initial.sp,0,0x5292); frame(ram,initial.sp,2,0x523e);
    frame(ram,initial.sp,4,0x4071); frame(ram,initial.sp,6,0x50d1);
    frame(ram,initial.sp,12,0x5052); frame(ram,initial.sp,14,0x58f7);
    frame(ram,initial.sp,16,0x58cf); frame(ram,initial.sp,20,0x56e0);
    frame(ram,initial.sp,22,0x3a79); frame(ram,initial.sp,24,0x4315);
    frame(ram,initial.sp,26,0x42bc); frame(ram,initial.sp,28,0x429c);
    frame(ram,initial.sp,30,0x4d60);
    TheronV1ColdCpu cpu=initial; unsigned n=0,steps=0;
    while(cpu.pc!=0x52fd && steps++<20)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x52fd && cpu.sp==(uint8_t)(initial.sp-2u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    for (unsigned i=0;i<4;i++) {
        const unsigned off[]={0,14,16,26};
        cpu=initial; uint8_t *byte=&ram[0x100u+(uint8_t)(cpu.sp+off[i]+1u)];
        *byte^=1; assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID); *byte^=1;
    }
    cpu=initial;
    size_t idx=(0x80u-0x68u)*8192u+(0x52c8u&0x1fffu);
    cd[idx]^=1; assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID); cd[idx]^=1;
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!us) return 77;
    run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: authentic US geometry foreground stack and corrupt guards");
}
