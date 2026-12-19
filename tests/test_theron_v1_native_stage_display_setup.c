#include "theron_v1_native_stage_display_setup.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_stage_display_apply.h"
#include "theron_v1_native_stage_display_wait.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void put_frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t ret)
{
    ram[0x100u+(uint8_t)(sp+off+1u)]=(uint8_t)ret;
    ram[0x100u+(uint8_t)(sp+off+2u)]=(uint8_t)(ret>>8);
}
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeStageDisplaySetupSource src={0};
    assert(theron_v1_native_stage_display_setup_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_stage_display_setup_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(8192,1),*cd=calloc(262144,1),backup[2048]={0};
    assert(ram && cd);
    /* Project the original bank-$80 source, accounting for raw sector headers. */
    size_t base=jp ? 0x25f800u : 0x260000u;
    for (unsigned i=0;i<8192;i++) {
        size_t user=base+0x4000u+i,raw=user/2048u*2352u+16u+user%2048u;
        assert(raw<(size_t)len); cd[(0x80u-0x68u)*8192u+i]=track[raw];
    }
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu initial={.pc=jp ? 0x51ce : 0x5198,.a=0x44,
        .x=0x55,.y=0x66,.p=0x41,.sp=0xf9};
    put_frame(ram,initial.sp,0,jp ? 0x50c5 : 0x509f);
    put_frame(ram,initial.sp,2,jp ? 0x5027 : 0x5020);
    uint8_t lo,hi;
    assert(theron_v1_scene_cold_bus_read(&bus,0x4f8b,&lo));
    assert(theron_v1_scene_cold_bus_read(&bus,0x4f8c,&hi));
    TheronV1ColdCpu cpu=initial;
    unsigned n=0,total=0;
    TheronV1NativeStageDisplaySetupResult r=THERON_STAGE_DISPLAY_SETUP_STEP;
    for (unsigned i=0;i<40 && r==THERON_STAGE_DISPLAY_SETUP_STEP;i++) {
        r=theron_v1_native_stage_display_setup_step(&src,&bus,&cpu,&n);
        assert(r!=THERON_STAGE_DISPLAY_SETUP_INVALID); total+=n;
    }
    assert(r==THERON_STAGE_DISPLAY_SETUP_CALL && cpu.pc==(jp ? 0x51b3 : 0x517d));
    assert(total==90 && cpu.sp==0xf5 && cpu.x==initial.x && cpu.y==initial.y);
    uint8_t v;
    assert(theron_v1_scene_cold_bus_read(&bus,jp ? 0x5ca2 : 0x5c20,&v) && v==(uint8_t)(lo-1u));
    assert(theron_v1_scene_cold_bus_read(&bus,jp ? 0x5ca3 : 0x5c21,&v) && v==hi);
    assert(theron_v1_scene_cold_bus_read(&bus,jp ? 0x5ca4 : 0x5c22,&v) && v==1);
    assert(theron_v1_scene_cold_bus_read(&bus,jp ? 0x5ca5 : 0x5c23,&v) && v==(jp ? 2 : 1));
    assert(ram[0x100u+0xf6u]==(uint8_t)(jp ? 0x51db : 0x51a5));
    assert(ram[0x100u+0xf7u]==0x51);
    cpu=initial; total=0;
    for (unsigned i=0;i<40 && cpu.pc!=(jp ? 0x51b3 : 0x517d);i++) {
        assert(theron_v1_native_stage_display_setup_owns(&bus,&cpu,jp));
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        total+=n;
    }
    assert(cpu.pc==(jp ? 0x51b3 : 0x517d) && total==90 && cpu.sp==0xf5);
    /* Continue with the actual saved registers and return frames. */
    total=0;
    for (unsigned i=0;i<50 && cpu.pc!=(jp ? 0x5d0e : 0x5c8c);i++) {
        assert(theron_v1_native_stage_display_apply_owns(&bus,&cpu,jp));
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        total+=n;
    }
    assert(cpu.pc==(jp ? 0x5d0e : 0x5c8c) && total==100 && cpu.sp==0xf3);
    for (unsigned i=0;i<4;i++) {
        uint8_t from,to;
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp ? 0x5ca2 : 0x5c20)+i),&from));
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4f8b+i),&to) && from==to);
    }
    total=0;
    for (unsigned i=0;i<30 && cpu.pc!=(jp ? 0x5d21 : 0x5c9f);i++) {
        assert(theron_v1_native_stage_display_wait_owns(&bus,&cpu,jp));
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        total+=n;
    }
    assert(cpu.pc==(jp ? 0x5d21 : 0x5c9f) && total==32);
    cpu=initial;
    put_frame(ram,cpu.sp,0,0x1234);
    assert(theron_v1_native_stage_display_setup_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_SETUP_INVALID);
    put_frame(ram,cpu.sp,0,jp ? 0x50c5 : 0x509f);
    size_t idx=(0x80u-0x68u)*8192u+(initial.pc&0x1fffu);
    cd[idx]^=1u;
    assert(theron_v1_native_stage_display_setup_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_SETUP_INVALID);
    assert(cpu.pc==initial.pc && cpu.sp==initial.sp);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    if (us) run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original stage display setup and guarded handoff"); return 0;
}
