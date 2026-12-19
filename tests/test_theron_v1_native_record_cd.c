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
static void run(const char *path,const char *md5,bool jp,uint8_t *rom)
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
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048,
        .system_rom=rom,.rom_size=rom ? THERON_COLD_BUS_ROM_BYTES : 0};
    uint8_t mpr[]={0xff,0xf8,0x80,0x68,0x69,0x6a,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu initial={.pc=jp ? 0x51e4 : 0x51ae,.sp=0xe0,.a=0x45,.x=0x56,.y=0x78,.p=0x41};
    frame(ram,initial.sp,0,jp ? 0x5059 : 0x504f);
    frame(ram,initial.sp,2,jp ? 0x58d4 : 0x585a);
    frame(ram,initial.sp,6,jp ? 0x575a : 0x56e0);
    frame(ram,initial.sp,10,0x4315); frame(ram,initial.sp,12,0x42bc);
    frame(ram,initial.sp,14,0x429c); frame(ram,initial.sp,16,0x4d60);
    ram[0xf8]=7; ram[0xf9]=0x53; ram[0xfe]=0x34; ram[0xff]=0x42; ram[0xe7]=0x81;
    TheronV1ColdCpu cpu=initial; unsigned n=0,steps=0; bool bios=false,service=false;
    while(cpu.pc!=(jp ? 0x505a : 0x5050) && steps++<100) {
        bios |= cpu.pc==0xe0d8; service |= cpu.pc==0xc142;
        if (rom && cpu.pc==0xe0d8) {
            rom[0xd8]^=1u;
            assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
            rom[0xd8]^=1u;
        }
        assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    }
    assert(steps<100 && bios && service && cpu.sp==(uint8_t)(initial.sp+2u) && cpu.x==initial.x && cpu.y==initial.y);
    assert(cpu.a==7 && bus.mpr[6]==0x6b && ram[0xf8]==7 && ram[0xf9]==0x53 &&
        ram[0xfe]==0x34 && ram[0xff]==0x42 && ram[0xe7]==1 && ram[0x2e1]==9 && ram[0x2e2]==0x53);
    cpu=initial; frame(ram,cpu.sp,0,0x1234);
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    frame(ram,cpu.sp,0,jp ? 0x5059 : 0x504f);
    size_t idx=(0x80u-0x68u)*8192u+((jp ? 0x51e4u : 0x51aeu)&0x1fffu);
    cd[idx]^=1; assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID); cd[idx]^=1;
    while(cpu.pc!=0xfe15) assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_STEP);
    assert(bus.mpr[6]==2); ram[0x100u+(uint8_t)(cpu.sp+1u)]^=1u;
    assert(theron_v1_native_loaded_entry_step(&bus,&cpu,&n)==THERON_LOADED_ENTRY_INVALID);
    free(track);free(ram);free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) { puts("SKIP: private Track 02 media not staged"); return 77; }
    uint8_t *rom=NULL;
    const char *card=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (card) {
        FILE *f=fopen(card,"rb"); assert(f && !fseek(f,512,SEEK_SET));
        rom=malloc(THERON_COLD_BUS_ROM_BYTES); assert(rom);
        assert(fread(rom,1,THERON_COLD_BUS_ROM_BYTES,f)==THERON_COLD_BUS_ROM_BYTES);
        fclose(f);
    }
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",true,rom);
    run(us,"f23601102138f87c33025877767ebf76",false,rom);
    free(rom);
    puts("PASS: original JP/US wrapper, service, bank restore and corrupted guards");
}
