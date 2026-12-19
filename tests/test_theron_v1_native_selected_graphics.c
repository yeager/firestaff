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
    /* Selected display toggle calls the graphics table builder.
     * US stack observed at $536E; JP uses corresponding source call sites. */
    TheronV1ColdCpu initial={.pc=jp ? 0x53e8 : 0x536e,.sp=0xdb,
        .p=0x81,.a=0xf0,.x=4,.y=5};
    frame(ram,initial.sp,0,jp ? 0x5cb5 : 0x5c33);
    frame(ram,initial.sp,2,jp ? 0x5c9a : 0x5c18);
    frame(ram,initial.sp,4,jp ? 0x5d10 : 0x5c8e);
    frame(ram,initial.sp,6,jp ? 0x51b8 : 0x5182);
    frame(ram,initial.sp,8,jp ? 0x5153 : 0x511d);
    frame(ram,initial.sp,10,0x1806);
    frame(ram,initial.sp,12,jp ? 0x5131 : 0x50fc);
    frame(ram,initial.sp,14,jp ? 0x5117 : 0x50e5);
    frame(ram,initial.sp,16,jp ? 0x5087 : 0x507a);
    frame(ram,initial.sp,18,jp ? 0x5971 : 0x58f7);
    frame(ram,initial.sp,20,jp ? 0x5949 : 0x58cf);
    frame(ram,initial.sp,22,0xec79);
    frame(ram,initial.sp,24,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,26,0x3a79);
    frame(ram,initial.sp,28,0x4670);
    frame(ram,initial.sp,30,0x42bc);
    frame(ram,initial.sp,32,0x429c);
    assert(theron_v1_scene_cold_bus_write(&bus,0x4fb8,1));
    TheronV1ColdCpu cpu=initial;
    unsigned n=0,steps=0;
    uint16_t end=jp ? 0x5405 : 0x538b;
    while(cpu.pc!=end && steps++<20) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&n);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"jp=%d pc=%04x sp=%02x result=%d\n",jp,pc,cpu.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==end && cpu.sp==(uint8_t)(initial.sp-1u));
    cpu=initial;
    uint8_t opcode;
    assert(theron_v1_scene_cold_bus_read(&bus,initial.pc,&opcode));
    assert(theron_v1_scene_cold_bus_write(&bus,initial.pc,(uint8_t)(opcode^1u)));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(theron_v1_scene_cold_bus_write(&bus,initial.pc,opcode));
    ram[0x100u+(uint8_t)(initial.sp+7u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(initial.sp+7u)]^=1;
    ram[0x100u+(uint8_t)(initial.sp+25u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    /* The toggle resumes its graphics call with the same selected frame. */
    ram[0x100u+(uint8_t)(initial.sp+25u)]^=1;
    cpu=initial;
    cpu.pc=jp ? 0x5cb6 : 0x5c34;
    cpu.sp=(uint8_t)(initial.sp+2u);
    TheronV1ColdCpu resume=cpu;
    steps=0;
    end=jp ? 0x5cd1u : 0x5c4fu;
    while(cpu.pc!=end && steps++<20) {
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==end && cpu.sp==resume.sp);
    cpu=resume;
    ram[0x100u+(uint8_t)(resume.sp+5u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(resume.sp+5u)]^=1;
    ram[0x100u+(uint8_t)(resume.sp+23u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    /* The selected toggle continues into the byte-stream loop. */
    ram[0x100u+(uint8_t)(resume.sp+23u)]^=1;
    cpu=resume;
    cpu.pc=jp ? 0x5cd1 : 0x5c4f;
    TheronV1ColdCpu stream=cpu;
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x5ceb : 0x5c69) && cpu.sp==(uint8_t)(stream.sp-4u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    cpu=stream;
    ram[0x100u+(uint8_t)(stream.sp+5u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(stream.sp+5u)]^=1;
    ram[0x100u+(uint8_t)(stream.sp+23u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(stream.sp+23u)]^=1;
    cpu=stream;
    steps=0;
    while(cpu.pc!=(jp ? 0x550cu : 0x5492u) && steps++<200)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x550cu : 0x5492u));
    steps=0;
    while(cpu.pc!=(jp ? 0x5d0cu : 0x5c8au)+1u && steps++<100)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x5d0du : 0x5c8bu));
    /* The selected toggle calls the graphics service after its delay. */
    cpu=resume;
    cpu.pc=jp ? 0x5cda : 0x5c58;
    TheronV1ColdCpu graphics=cpu;
    steps=0;
    while(cpu.pc!=(jp ? 0x54b3u : 0x5439u) && steps++<8)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x54b3u : 0x5439u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    cpu=graphics;
    ram[0x100u+(uint8_t)(graphics.sp+5u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(graphics.sp+5u)]^=1;
    ram[0x100u+(uint8_t)(graphics.sp+23u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    /* The second toggle branch calls the same graphics service. */
    ram[0x100u+(uint8_t)(graphics.sp+23u)]^=1;
    cpu=resume;
    cpu.pc=jp ? 0x5cae : 0x5c2c;
    frame(ram,cpu.sp,0,jp ? 0x5c9f : 0x5c1d);
    TheronV1ColdCpu second=cpu;
    for (unsigned i=0;i<3;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==(jp ? 0x53e8u : 0x536eu));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    cpu=second;
    ram[0x100u+(uint8_t)(second.sp+5u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(second.sp+5u)]^=1;
    ram[0x100u+(uint8_t)(second.sp+23u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original JP/US selected graphics prefix with corrupt opcode and frame rejection");
}
