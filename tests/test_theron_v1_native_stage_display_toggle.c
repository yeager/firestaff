#include "theron_v1_native_stage_display_toggle.h"
#include "theron_v1_native_loaded_entry.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
    TheronV1NativeStageDisplayToggleSource src={0};
    assert(theron_v1_native_stage_display_toggle_read(track,(size_t)len,md5,&src));
    assert(!theron_v1_native_stage_display_toggle_read(track,(size_t)len,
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
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x84,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    for (unsigned off=0;off<2;off++) {
        TheronV1ColdCpu initial={.pc=(uint16_t)((jp ? 0x5ca7u : 0x5c25u)+(off ? 7u : 0u)),
            .a=0x44,.x=0x55,.y=0x66,.p=0x41,.sp=0xf1};
        frame(ram,initial.sp,0,jp ? (off ? 0x5c9f : 0x5c9a) : (off ? 0x5c1d : 0x5c18));
        frame(ram,initial.sp,2,jp ? 0x5d10 : 0x5c8e);
        frame(ram,initial.sp,4,jp ? 0x51b8 : 0x5182);
        frame(ram,initial.sp,6,jp ? 0x51db : 0x51a5);
        frame(ram,initial.sp,10,jp ? 0x50c5 : 0x509f);
        frame(ram,initial.sp,12,jp ? 0x5027 : 0x5020);
        TheronV1ColdCpu cpu=initial;
        unsigned n=0,total=0;
        TheronV1NativeStageDisplayToggleResult r=THERON_STAGE_DISPLAY_TOGGLE_STEP;
        bool graphics=false,loop=false;
        for (unsigned i=0;i<100000 && r==THERON_STAGE_DISPLAY_TOGGLE_STEP;i++) {
            graphics |= cpu.pc==(jp ? 0x53e8 : 0x536e);
            loop |= cpu.pc==(jp ? 0x5405 : 0x538b);
            if (i==0) {
                assert(theron_v1_native_stage_display_toggle_owns(&bus,&cpu,jp));
                assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
            } else r=theron_v1_native_stage_display_toggle_step(&src,&bus,&cpu,&n);
            assert(r!=THERON_STAGE_DISPLAY_TOGGLE_INVALID); total+=n;
        }
        assert(graphics && loop && total>0);
        assert(r==THERON_STAGE_DISPLAY_TOGGLE_CALL || r==THERON_STAGE_DISPLAY_TOGGLE_RETURN);
        if (r==THERON_STAGE_DISPLAY_TOGGLE_CALL) {
            assert(cpu.pc==(jp ? 0x5237 : 0x51f9));
            assert(ram[0x100u+(uint8_t)(cpu.sp+1u)]==(uint8_t)(jp ? 0x5440 : 0x53c6));
            assert(ram[0x100u+(uint8_t)(cpu.sp+2u)]==(jp ? 0x54 : 0x53));
        } else {
            assert(cpu.pc==(jp ? 0x5cb6 : 0x5c34));
        }
        cpu=initial; frame(ram,cpu.sp,0,0x1234);
        assert(theron_v1_native_stage_display_toggle_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_TOGGLE_INVALID);
        frame(ram,cpu.sp,0,jp ? (off ? 0x5c9f : 0x5c9a) : (off ? 0x5c1d : 0x5c18));
        size_t idx=(0x80u-0x68u)*8192u+((jp ? 0x53e8u : 0x536eu)&0x1fffu);
        cd[idx]^=1u;
        assert(theron_v1_native_stage_display_toggle_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_TOGGLE_INVALID);
        cd[idx]^=1u;
        TheronV1ColdMemoryValidity *known=malloc(sizeof *known); assert(known);
        memset(known,0xff,sizeof *known);
        bus.validity=known;
        size_t bit=(0x80u-0x68u)*8192u+((jp ? 0x53e8u : 0x536eu)&0x1fffu);
        known->cd_known[bit>>3]&=(uint8_t)~(1u<<(bit&7u));
        assert(theron_v1_native_stage_display_toggle_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_TOGGLE_INVALID);
        bus.validity=NULL; free(known);
    }
    /* The graphics RTS resumes the source after the nested JSR. */
    {
        TheronV1ColdCpu cpu={.pc=(uint16_t)((jp ? 0x53e8u : 0x536eu)+85u),.sp=0xe9};
        frame(ram,cpu.sp,0,jp ? 0x5cb5 : 0x5c33);
        frame(ram,cpu.sp,2,jp ? 0x5c9a : 0x5c18);
        frame(ram,cpu.sp,4,jp ? 0x5d10 : 0x5c8e);
        frame(ram,cpu.sp,6,jp ? 0x51b8 : 0x5182);
        frame(ram,cpu.sp,8,jp ? 0x51db : 0x51a5);
        frame(ram,cpu.sp,12,jp ? 0x50c5 : 0x509f);
        frame(ram,cpu.sp,14,jp ? 0x5027 : 0x5020);
        unsigned n=0;
        assert(theron_v1_native_stage_display_toggle_step(&src,&bus,&cpu,&n)==THERON_STAGE_DISPLAY_TOGGLE_RETURN);
        assert(cpu.pc==(jp ? 0x5cb6 : 0x5c34) && cpu.sp==0xeb && n==7);
    }
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    if (us) run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original toggle, graphics and guarded scale handoff"); return 0;
}
