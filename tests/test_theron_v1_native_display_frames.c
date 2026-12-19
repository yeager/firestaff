#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_track02.h"
#include "theron_v1_dungeon_handoff.h"
static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t v)
{
    ram[0x100u+(uint8_t)(sp+off+1u)]=(uint8_t)v;
    ram[0x100u+(uint8_t)(sp+off+2u)]=(uint8_t)(v>>8);
}
static void chain(uint8_t *ram,uint8_t sp,unsigned d,bool jp,bool on)
{
    frame(ram,sp,d,jp ? (on?0x5c9a:0x5c9f) : (on?0x5c18:0x5c1d));
    frame(ram,sp,d+2,jp ? 0x5d10 : 0x5c8e);
    frame(ram,sp,d+4,jp ? 0x51b8 : 0x5182);
    frame(ram,sp,d+6,jp ? 0x51db : 0x51a5);
    frame(ram,sp,d+10,jp ? 0x50c5 : 0x509f);
    frame(ram,sp,d+12,jp ? 0x5027 : 0x5020);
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
    for (unsigned on=0;on<2;on++) {
        TheronV1ColdCpu cpu={.pc=jp ? 0x543e : 0x53c4,.sp=0xe9,.p=0};
        unsigned n=0;
        frame(ram,cpu.sp,0,jp ? 0x5cb5 : 0x5c33);
        chain(ram,cpu.sp,2,jp,on);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==(jp ? 0x5237 : 0x51f9) && n==7);
        for (unsigned i=0;i<32 && cpu.pc!=(jp ? 0x5441 : 0x53c7);i++)
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==(jp ? 0x5441 : 0x53c7) && cpu.sp==0xe9);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        /* A crossed regional root or a corrupt nested word must fail closed. */
        cpu=(TheronV1ColdCpu){.pc=jp ? 0x543e : 0x53c4,.sp=0xe9};
        frame(ram,cpu.sp,14,jp ? 0x5020 : 0x5027);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
        chain(ram,cpu.sp,2,jp,on);
        frame(ram,cpu.sp,0,0x1234);
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
        frame(ram,cpu.sp,0,jp ? 0x5c9a : 0x5c18);
        chain(ram,cpu.sp,0,jp,on);
        cpu.pc=jp ? 0x5cb6 : 0x5c34;
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        assert(cpu.pc==(jp ? 0x5cb9 : 0x5c37) && n==5);
    }
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    if (us) run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original JP/US scale, graphics return and crossed frames");
}
