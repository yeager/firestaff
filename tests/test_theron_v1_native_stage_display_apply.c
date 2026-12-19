#include "theron_v1_native_stage_display_apply.h"
#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void frame(uint8_t *ram,uint8_t sp,unsigned off,uint16_t ret)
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
    TheronV1NativeStageDisplayApplySource src={0};
    assert(theron_v1_native_stage_display_apply_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_stage_display_apply_read(track,(size_t)len,
        "00000000000000000000000000000000",&src));
    uint8_t *ram=calloc(8192,1),*cd=calloc(262144,1),backup[2048]={0};
    assert(ram && cd);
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
    TheronV1ColdCpu initial={.pc=jp ? 0x51b3 : 0x517d,.a=0x44,
        .x=0x55,.y=0x66,.p=0x41,.sp=0xf5};
    frame(ram,initial.sp,0,jp ? 0x51db : 0x51a5);
    frame(ram,initial.sp,4,jp ? 0x50c5 : 0x509f);
    frame(ram,initial.sp,6,jp ? 0x5027 : 0x5020);
    uint8_t table[4];
    for (unsigned i=0;i<4;i++)
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)((jp ? 0x5ca2 : 0x5c20)+i),&table[i]));
    TheronV1ColdCpu cpu=initial;
    unsigned n=0,total=0;
    TheronV1NativeStageDisplayApplyResult r=THERON_STAGE_DISPLAY_APPLY_STEP;
    for (unsigned i=0;i<50 && r==THERON_STAGE_DISPLAY_APPLY_STEP;i++) {
        r=theron_v1_native_stage_display_apply_step(&src,&bus,&cpu,&n);
        assert(r!=THERON_STAGE_DISPLAY_APPLY_INVALID); total+=n;
    }
    assert(r==THERON_STAGE_DISPLAY_APPLY_CALL && cpu.pc==(jp ? 0x5d0e : 0x5c8c));
    assert(total==100 && cpu.sp==0xf3 && cpu.x==4 && cpu.y==0);
    for (unsigned i=0;i<4;i++) {
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4f8b+i),&v) && v==table[i]);
    }
    uint8_t v;
    assert(theron_v1_scene_cold_bus_read(&bus,0x4fd1,&v) && v==0);
    assert(ram[0x100u+0xf4u]==(uint8_t)(jp ? 0x51b8 : 0x5182));
    assert(ram[0x100u+0xf5u]==0x51);
    cpu=initial; total=0;
    for (unsigned i=0;i<50 && cpu.pc!=(jp ? 0x5d0e : 0x5c8c);i++) {
        assert(theron_v1_native_stage_display_apply_owns(&bus,&cpu,jp));
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
        total+=n;
    }
    assert(cpu.pc==(jp ? 0x5d0e : 0x5c8c) && total==100 && cpu.sp==0xf3);
    cpu=initial; frame(ram,cpu.sp,0,0x1234);
    assert(theron_v1_native_stage_display_apply_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_APPLY_INVALID);
    frame(ram,cpu.sp,0,jp ? 0x51db : 0x51a5);
    size_t idx=(0x80u-0x68u)*8192u+((jp ? 0x5c77u : 0x5bf5u)&0x1fffu);
    cd[idx]^=1u;
    assert(theron_v1_native_stage_display_apply_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_APPLY_INVALID);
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
    puts("PASS: original display copy and guarded next call"); return 0;
}
