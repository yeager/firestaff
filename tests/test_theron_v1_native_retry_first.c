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
    /* Explicit constructed foreground frame, with original instruction bytes. */
    TheronV1ColdCpu initial={.pc=jp ? 0x5074 : 0x5067,.sp=0xe0};
    frame(ram,initial.sp,0,jp ? 0x5971 : 0x58f7);
    frame(ram,initial.sp,2,jp ? 0x5949 : 0x58cf);
    frame(ram,initial.sp,6,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,8,0x3a79); frame(ram,initial.sp,10,0x4315);
    frame(ram,initial.sp,12,0x42bc); frame(ram,initial.sp,14,0x429c);
    frame(ram,initial.sp,16,0x4d60);
    for (unsigned match=0;match<2;match++) {
        ram[0xf8]=match ? (jp ? 0x8f : 1) : 0;
        ram[0xf9]=0x81;
        TheronV1ColdCpu cpu=initial; unsigned n=0,steps=0;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        assert(n==8 && cpu.pc==(jp ? 0x50a2 : 0x5088) && cpu.sp==(uint8_t)(initial.sp-2));
        uint16_t end=match ? (jp ? 0x5111 : 0x50df) : (jp ? 0x5078 : 0x506b);
        while(cpu.pc!=end && steps++<30) {
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&n);
            if (r!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"jp=%d match=%u pc=%04x sp=%02x p=%02x result=%d\n",jp,match,cpu.pc,cpu.sp,cpu.p,r);
            assert(r==THERON_LOADED_ENTRY_STEP);
        }
        assert(steps<30 && cpu.pc==end);
        assert(cpu.sp==(uint8_t)(initial.sp+(match ? -4 : 0)));
        assert((cpu.p&1u)==1u);
    }
    TheronV1ColdCpu branch=initial; unsigned cycles;
    branch.pc=(uint16_t)(initial.pc+2u); branch.p=0;
    assert(theron_v1_native_loaded_entry_step(&bus,&branch,&cycles)==THERON_LOADED_ENTRY_STEP);
    assert(branch.pc==(jp ? 0x5023 : 0x501c) && cycles==4);
    TheronV1ColdCpu cpu=initial; unsigned n;
    ram[0x100u+(uint8_t)(initial.sp+3u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(initial.sp+3u)]^=1;
    size_t idx=(0x80u-0x68u)*8192u+((jp ? 0x5074u : 0x5067u)&0x1fffu);
    cd[idx]^=1; assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original JP/US retry pointer comparison and corrupt guards");
}
