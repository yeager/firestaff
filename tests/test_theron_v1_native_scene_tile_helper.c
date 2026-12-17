#include "theron_v1_native_scene_tile_helper.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileHelperSource s;
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&s));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t vals[]={0,1,0x7f,0x80,0xff};
    for (unsigned k=0;k<sizeof vals;k++) {
        memset(ram,0,8192);
        for (unsigned i=0;i<6;i++) ram[0xbb-i]=(uint8_t)(0x51u+i);
        ram[0xd6]=vals[k]; ram[0x4d]=ram[0x4e]=ram[0x4f]=ram[0x50]=0xff;
        TheronV1ColdCpu cpu={.pc=s.entry_pc,.a=0x93,.x=0x12,.y=0x74,.sp=0xee,.p=0};
        unsigned cycles=0,steps=0,tdd=0;
        TheronV1NativeSceneTileHelperResult r=THERON_NATIVE_TILE_HELPER_STEP;
        while (r==THERON_NATIVE_TILE_HELPER_STEP && steps++<100) {
            uint16_t pc=cpu.pc;
            r=theron_v1_native_scene_tile_helper_step(&s,&bus,&cpu,&cycles);
            if (r==THERON_NATIVE_TILE_HELPER_INVALID) fprintf(stderr,"invalid %04x sp %02x\n",pc,cpu.sp);
            assert(r!=THERON_NATIVE_TILE_HELPER_INVALID && cycles);
            if (cycles>20u) { assert(cycles==53u); ++tdd; }
        }
        assert(r==THERON_NATIVE_TILE_HELPER_CALL && cpu.pc==s.next_pc && cpu.sp==0xea);
        assert(cpu.a==0x93 && cpu.x==0x12 && cpu.y==0x74 && tdd==1);
        assert(!ram[0x4d] && !ram[0x4e] && !ram[0x4f] && !ram[0x50]);
        assert(ram[0xd6]==(uint8_t)(vals[k]+7u));
        unsigned dst=0x300u+(uint8_t)(vals[k]+7u-(vals[k]>=249u ? 1u : 2u));
        for (unsigned i=0;i<6;i++) assert(ram[dst-i]==(uint8_t)(0x51u+i));
    }
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene tile helper"); return 0;
}
