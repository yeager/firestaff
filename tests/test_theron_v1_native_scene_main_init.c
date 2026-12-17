#include "theron_v1_native_scene_main_init.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void test(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)len); assert(media);
    assert(fread(media,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeMainInitSource s;
    assert(theron_v1_native_main_init_read(media,(size_t)len,md5,&s));
    media[0]^=1;
    assert(!theron_v1_native_main_init_read(media,(size_t)len,md5,&s));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    assert(ram && cd);
    size_t base=jp?0x81800u:0x82000u;
    assert(scene_media_copy_user(media,(size_t)len,md5,base+12u*8192u,cd+12u*8192u,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base+5u*8192u,cd+5u*8192u,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base,cd,8192u));
    assert(scene_media_copy_user(media,(size_t)len,md5,base+7u*8192u,cd+7u*8192u,8192u));
    free(media);
    memcpy(cd+0x11f,s.main,sizeof s.main);
    memcpy(cd+(s.palette_pc&8191u),s.palette,sizeof s.palette);
    memcpy(cd+(s.mapper_pc&8191u),s.mapper,sizeof s.mapper);
    memcpy(cd+(s.wrapper_pc&8191u),s.wrapper,sizeof s.wrapper);
    memcpy(cd+7u*8192u+0x1570,s.first,sizeof s.first);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x6b,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    ram[0]=0x68; ram[0x1fe]=0x5c; ram[0x1ff]=0x40;
    TheronV1ColdCpu cpu={.pc=0x411f,.sp=0xfd,.x=3,.y=4,.p=4};
    TheronV1NativeMainInit state={0};
    unsigned cycles=0,steps=0;
    bool child=false,palette=false,upload=false,writer=false,returned_upload=false,route=false,inner=false;
    for(;steps<20000;++steps) {
        uint16_t pc=cpu.pc;
        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles);
        if(r==THERON_MAIN_INIT_INVALID) fprintf(stderr,"invalid pc=%04x sp=%02x m3=%02x m6=%02x step=%u\n",pc,cpu.sp,bus.mpr[3],bus.mpr[6],steps);
        assert(r!=THERON_MAIN_INIT_INVALID && cycles && cycles<=8);
        if(pc==0xd570) { child=true; assert(bus.mpr[6]==0x6f); }
        if(pc==s.palette_pc) palette=true;
        if(pc==s.upload_pc) { upload=true; assert(bus.mpr[6]==0x6d && bus.mpr[3]==0x74); }
        if(pc==s.writer_pc) { writer=true; }
        if(pc==s.route_pc) route=true;
        if(pc==s.route_inner_pc) inner=true;
        if(upload && pc==s.wrapper_pc+0x45u) returned_upload=true;
        if(r==THERON_MAIN_INIT_FAR_CHILD) {
            fprintf(stderr,"external %04x return %04x steps %u\n",cpu.pc,state.external_resume_pc,steps);
            assert(cpu.pc==(jp?0x5034:0x5039) && bus.mpr[6]==0x6f &&
                ram[0x3e]==3 && ram[0x29]==3 && route && inner);
            break;
        }
    }
    assert(child && palette && upload && writer && returned_upload);
    cpu.pc=0x411f; cpu.sp=0xfd; cpu.p=4; state=(TheronV1NativeMainInit){0};
    bus.mpr[6]=0x6b; ram[0x61]=1;
    bool nested=false;
    for(unsigned i=0;i<150;++i) {
        TheronV1NativeMainInitResult r=theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles);
        assert(r!=THERON_MAIN_INIT_INVALID);
        if(r==THERON_MAIN_INIT_FAR_CHILD) {
            assert(cpu.pc==0xce53 && bus.mpr[6]==0x6f);
            nested=true; break;
        }
    }
    assert(nested);
    cd[0x11f]^=1; cpu.pc=0x411f; state=(TheronV1NativeMainInit){0};
    assert(theron_v1_native_main_init_step(&s,&state,&bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
    free(ram); free(cd); printf("PASS %s main init\n",jp?"JP":"US");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_US_RAW");
    if(!jp && !us) return 77;
    if(jp) test(jp,THERON_TRACK02_MD5_JP_BIN,true);
    if(us) test(us,THERON_TRACK02_MD5_US_BIN,false);
    return 0;
}
