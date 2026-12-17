#include "theron_v1_native_scene_reference.h"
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
    TheronV1NativeSceneReferenceSource s;
    TheronV1NativeSceneTileHelperSource tile;
    assert(theron_v1_native_scene_reference_read(track,(size_t)len,md5,&s));
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&tile));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0}; assert(ram && cd);
    assert(scene_media_copy_user(track,(size_t)len,md5,jp?0x81800u:0x82000u,cd,8192));
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdMappedBus bus;
    const uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    const uint8_t vals[]={0,1,44,45,46,0x80,0xff};
    for (unsigned i=0;i<sizeof vals;i++) for (unsigned j=0;j<sizeof vals;j++) {
        memset(ram,0,8192); ram[0x2d]=45; ram[0x2e]=46; ram[0x1ef]=0xff; ram[0x1f0]=0x8f;
        TheronV1ColdCpu cpu={.pc=s.entry_pc,.x=vals[i],.y=vals[j],.sp=0xee};
        TheronV1NativeSceneReferenceResult r=THERON_NATIVE_REFERENCE_STEP;
        unsigned n=0,steps=0;
        while (r==THERON_NATIVE_REFERENCE_STEP && steps++<200) {
            uint16_t pc=cpu.pc;
            if (pc>=tile.trampoline_pc && pc<tile.trampoline_pc+sizeof tile.trampoline) {
                TheronV1NativeSceneTileHelperResult tr=theron_v1_native_scene_tile_helper_step(&tile,&bus,&cpu,&n);
                if (tr==THERON_NATIVE_TILE_HELPER_INVALID) fprintf(stderr,"bad tramp %04x\n",pc);
                assert(tr==THERON_NATIVE_TILE_HELPER_STEP && n);
            } else {
                r=theron_v1_native_scene_reference_step(&s,&bus,&cpu,&n);
                if (r==THERON_NATIVE_REFERENCE_INVALID) fprintf(stderr,"bad ref %04x x=%02x y=%02x\n",pc,vals[i],vals[j]);
                assert(r!=THERON_NATIVE_REFERENCE_INVALID && n);
                if (r==THERON_NATIVE_REFERENCE_TRAMPOLINE) r=THERON_NATIVE_REFERENCE_STEP;
            }
        }
        bool valid=vals[i]<45 && vals[j]<46;
        if (valid) assert(r==THERON_NATIVE_REFERENCE_LOOKUP && cpu.pc==s.lookup_pc);
        else assert(r==THERON_NATIVE_REFERENCE_RETURN && cpu.pc==0x9000 && cpu.sp==0xf0 &&
            cpu.x==0xfe && cpu.y==0xff);
    }
    free(track); free(ram); free(cd);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),*us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if (us) run(us,THERON_TRACK02_MD5_US_BIN,false);
    puts("PASS: live scene reference bounds and trampoline"); return 0;
}
