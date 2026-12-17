#include "theron_v1_native_scene_bitmap_setup.h"
#include "theron_v1_scene_bitmap.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint8_t rd(void *ctx,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(ctx,a,&v)); return v; }
static void wr(void *ctx,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(ctx,a,v)); }
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneBitmapSetupSource s,save;
    TheronV1SceneBitmapSource refsource;
    assert(theron_v1_native_scene_bitmap_setup_read(track,(size_t)len,md5,&s));
    assert(theron_v1_scene_bitmap_source_read(track,(size_t)len,md5,&refsource));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_bitmap_setup_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); track[0]^=1;
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048],bank[8192];
    assert(scene_media_copy_user(track,(size_t)len,md5,
        (scene_media_jp(md5)?0x81800u:0x82000u)+8192u,bank,sizeof bank));
    free(track);
    for (unsigned mode=0;mode<32;++mode) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u,bank,sizeof bank);
        ram[0xa0]=0; ram[0xa1]=0x22; ram[0x20]=mode%7;
        ram[0x23]=(uint8_t)mode; ram[0x24]=(uint8_t)(mode*3u);
        ram[0x25]=(uint8_t)(mode%9); ram[0x8f]=(uint8_t)(mode%7);
        ram[0x92]=(uint8_t)mode; ram[0x27]=(uint8_t)(mode&1);
        for (unsigned i=0;i<256;++i) ram[0x200+i]=(uint8_t)(i%11==0 ? 0 : (i*mode)&0xffu);
        memcpy(rr,ram,sizeof ram); memcpy(rc,cd,sizeof cd); memcpy(rb,backup,sizeof backup);
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
        TheronV1SceneColdBusStorage rst={.main_ram=rr,.main_size=sizeof rr,
            .cd_ram=rc,.cd_size=sizeof rc,.backup_ram=rb,.backup_size=sizeof rb};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
        TheronV1SceneColdMappedBus bus,ref;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        assert(theron_v1_scene_cold_bus_bind(&ref,&rst,mpr,false));
        TheronV1BitmapBlockBus flat={.context=&ref,.read=rd,.write=wr};
        assert(theron_v1_scene_bitmap_prepare(&refsource,&flat,false));
        rr[0xc4]=rr[0x8f];
        TheronV1ColdCpu cpu={.pc=0xc515,.sp=0xe0};
        unsigned steps=0,cycles=0;
        TheronV1NativeBitmapSetupResult r=THERON_NATIVE_BITMAP_SETUP_STEP;
        while (r==THERON_NATIVE_BITMAP_SETUP_STEP && steps++<100000)
            r=theron_v1_native_scene_bitmap_setup_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_BITMAP_SETUP_TILE && cpu.pc==0xc522 && cpu.sp==0xde);
        assert(!memcmp(ram,rr,0x100) && !memcmp(ram+0x200,rr+0x200,sizeof ram-0x200));
        assert(!memcmp(cd,rc,sizeof cd));
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene bitmap setup"); return 0;
}
