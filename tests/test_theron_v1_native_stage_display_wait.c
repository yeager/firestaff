#include "theron_v1_native_stage_display_wait.h"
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
    TheronV1NativeStageDisplayWaitSource src={0};
    assert(theron_v1_native_stage_display_wait_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_stage_display_wait_read(track,(size_t)len,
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
    /* Explicit counter/toggle vectors exercise both source branches. */
    for (unsigned count=1;count<=2;count++) for (unsigned toggle=0;toggle<2;toggle++) {
        TheronV1ColdCpu cpu={.pc=jp ? 0x5d0e : 0x5c8c,.a=0x44,
            .x=0x55,.y=0x66,.p=0x41,.sp=0xf3};
        frame(ram,cpu.sp,0,jp ? 0x51b8 : 0x5182);
        frame(ram,cpu.sp,2,jp ? 0x51db : 0x51a5);
        frame(ram,cpu.sp,6,jp ? 0x50c5 : 0x509f);
        frame(ram,cpu.sp,8,jp ? 0x5027 : 0x5020);
        assert(theron_v1_scene_cold_bus_write(&bus,0x4fd1,(uint8_t)count));
        assert(theron_v1_scene_cold_bus_write(&bus,0x4fd2,(uint8_t)toggle));
        unsigned total=0,n=0;
        TheronV1NativeStageDisplayWaitResult r=THERON_STAGE_DISPLAY_WAIT_STEP;
        for (unsigned i=0;i<30 && r==THERON_STAGE_DISPLAY_WAIT_STEP;i++) {
            r=theron_v1_native_stage_display_wait_step(&src,&bus,&cpu,&n);
            assert(r!=THERON_STAGE_DISPLAY_WAIT_INVALID); total+=n;
        }
        assert(r==THERON_STAGE_DISPLAY_WAIT_CALL);
        assert(cpu.pc==(count==2 ? (jp ? 0x5d21 : 0x5c9f) :
            toggle ? (jp ? 0x5cae : 0x5c2c) : (jp ? 0x5ca7 : 0x5c25)));
        assert(total==(count==2 ? 32u : toggle ? 41u : 39u));
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(&bus,0x4fd1,&v) && v==count-1u);
        assert(theron_v1_scene_cold_bus_read(&bus,0x4fd2,&v) &&
            v==(count==2 ? toggle : toggle^1u));
        uint16_t ret=count==2 ? (jp ? 0x5d15 : 0x5c93) :
            toggle ? (jp ? 0x5c9f : 0x5c1d) : (jp ? 0x5c9a : 0x5c18);
        assert(ram[0x100u+(uint8_t)(cpu.sp+1u)]==(uint8_t)ret &&
            ram[0x100u+(uint8_t)(cpu.sp+2u)]==(uint8_t)(ret>>8));
        assert(cpu.x==0x55 && cpu.y==0x66);
    }
    TheronV1ColdCpu cpu={.pc=jp ? 0x5d0e : 0x5c8c,.sp=0xf3};
    frame(ram,cpu.sp,0,0x1234);
    unsigned n=0;
    assert(theron_v1_native_stage_display_wait_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_WAIT_INVALID);
    frame(ram,cpu.sp,0,jp ? 0x51b8 : 0x5182);
    size_t idx=(0x80u-0x68u)*8192u+((jp ? 0x5c88u : 0x5c06u)&0x1fffu);
    cd[idx]^=1u;
    assert(theron_v1_native_stage_display_wait_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_WAIT_INVALID);
    assert(cpu.pc==(jp ? 0x5d0e : 0x5c8c) && cpu.sp==0xf3);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    if (us) run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original display countdown/toggle branches"); return 0;
}
