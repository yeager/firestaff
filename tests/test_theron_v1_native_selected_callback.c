#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    /* Live selected-display delay stack. JP counterpart is derived from
     * the authenticated call sites; the saved descriptor bytes vary. */
    assert(theron_v1_scene_cold_bus_write(&bus,0x4fd4,7));
    TheronV1ColdCpu initial={.pc=0x4f7a,.sp=0xdc,.p=0,.a=7,.x=4,.y=0};
    frame(ram,initial.sp,0,jp ? 0x5d2c : 0x5caa);
    ram[0x100u+(uint8_t)(initial.sp+3u)]=0x30;
    frame(ram,initial.sp,3,jp ? 0x5d15 : 0x5c93);
    frame(ram,initial.sp,5,jp ? 0x51b8 : 0x5182);
    frame(ram,initial.sp,7,jp ? 0x5153 : 0x511d);
    frame(ram,initial.sp,9,0x1806);
    frame(ram,initial.sp,11,jp ? 0x5131 : 0x50fc);
    frame(ram,initial.sp,13,jp ? 0x5117 : 0x50e5);
    frame(ram,initial.sp,15,jp ? 0x5087 : 0x507a);
    frame(ram,initial.sp,17,jp ? 0x5971 : 0x58f7);
    frame(ram,initial.sp,19,jp ? 0x5949 : 0x58cf);
    frame(ram,initial.sp,21,0xec79);
    frame(ram,initial.sp,23,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,25,0x3a79);
    frame(ram,initial.sp,27,0x4670);
    frame(ram,initial.sp,29,0x42bc);
    frame(ram,initial.sp,31,0x429c);
    TheronV1ColdCpu cpu=initial;
    unsigned n=0,steps=0;
    while(cpu.pc!=0x5cab && cpu.pc!=0x5d2d && steps++<10000) {
        uint16_t pc=cpu.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&cpu,&n);
        if(r!=THERON_LOADED_ENTRY_STEP) fprintf(stderr,"jp=%d pc=%04x sp=%02x result=%d\n",jp,pc,cpu.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP);
    }
    assert(cpu.pc==(jp ? 0x5d2d : 0x5cab) && cpu.sp==(uint8_t)(initial.sp+2u));
    assert(cpu.x==initial.x && cpu.y==initial.y && cpu.a==initial.a);
    /* Exercise the hot delay dispatch with an intact saved caller. */
    cpu=initial; cpu.pc=0x4f80; cpu.sp-=2; cpu.y=2;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x4f81 && cpu.y==1 && n==2);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(cpu.pc==0x4f80 && cpu.y==1 && n==4);
    /* Unknown stack bytes must remain unreadable through the fast path. */
    TheronV1ColdMemoryValidity validity;
    memset(&validity,0xff,sizeof validity);
    bus.validity=&validity;
    unsigned stack_byte=0x100u|(uint8_t)(initial.sp+1u);
    validity.main_known[stack_byte>>3]&=(uint8_t)~(1u<<(stack_byte&7u));
    cpu=initial;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    validity.main_known[stack_byte>>3]|=(uint8_t)(1u<<(stack_byte&7u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    cpu=initial; cpu.pc=0x4f80; cpu.sp-=2;
    unsigned code_byte=(0x80u-0x68u)*8192u+(0x4f7au&0x1fffu);
    validity.cd_known[code_byte>>3]&=(uint8_t)~(1u<<(code_byte&7u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    validity.cd_known[code_byte>>3]|=(uint8_t)(1u<<(code_byte&7u));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    bus.validity=NULL;
    cpu=initial;
    uint8_t opcode;
    assert(theron_v1_scene_cold_bus_read(&bus,0x4f7a,&opcode));
    assert(theron_v1_scene_cold_bus_write(&bus,0x4f7a,(uint8_t)(opcode^1u)));
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(theron_v1_scene_cold_bus_write(&bus,0x4f7a,opcode));
    ram[0x100u+(uint8_t)(initial.sp+6u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    ram[0x100u+(uint8_t)(initial.sp+6u)]^=1;
    ram[0x100u+(uint8_t)(initial.sp+24u)]^=1;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",true);
    run(us,"f23601102138f87c33025877767ebf76",false);
    puts("PASS: original JP/US selected display delay with saved descriptor and corrupt-frame rejection");
}
