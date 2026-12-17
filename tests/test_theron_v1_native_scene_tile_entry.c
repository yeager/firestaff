#include "theron_v1_native_scene_tile_entry.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneTileEntrySource s,save;
    assert(theron_v1_native_scene_tile_entry_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_tile_entry_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048];
    for (unsigned flag=0;flag<256;++flag) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u+0x522u,s.call,sizeof s.call);
        memcpy(cd+8192u+0x618u,s.tile,sizeof s.tile);
        memcpy(cd+(s.mapper_pc&0x1fffu),s.mapper,sizeof s.mapper);
        ram[0]=0x68; ram[0x20]=3; ram[0xa0]=0; ram[0xa1]=0x22;
        ram[0x203]=(uint8_t)flag; ram[0x204]=0x11;
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x75,0x76,0x69,0};
        TheronV1SceneColdMappedBus bus;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        TheronV1ColdCpu cpu={.pc=0xc522,.sp=0xe0};
        unsigned steps=0,cycles=0;
        TheronV1NativeTileEntryResult r=THERON_NATIVE_TILE_ENTRY_STEP;
        while (r==THERON_NATIVE_TILE_ENTRY_STEP && steps++<80)
            r=theron_v1_native_scene_tile_entry_step(&s,&bus,&cpu,&cycles);
        if (!flag) {
            assert(r==THERON_NATIVE_TILE_ENTRY_EMPTY && cpu.pc==0xc612 && cpu.sp==0xde);
        } else {
            assert(r==THERON_NATIVE_TILE_ENTRY_PLANES && cpu.pc==0xc64d);
            assert(ram[0x9b]==0 && ram[0x9e]==((flag&0x20)?0:flag));
            if (flag&0x20u) {
                assert(cpu.sp==0xdb && cpu.a==1 && cpu.y==1);
                assert(bus.mpr[3]==0x74 && ram[0xa0]==0x11 && ram[0xa1]==0x63+(flag&31));
                assert(ram[0x1de]==5 && ram[0x1dd]==0 && ram[0x1dc]==0x22);
            } else assert(cpu.sp==0xde && cpu.a==0 && cpu.y==4 && bus.mpr[3]==0x69);
        }
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene tile entry"); return 0;
}
