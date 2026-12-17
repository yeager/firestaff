#include "theron_v1_native_scene_tile_cursor.h"
#include "theron_v1_bitmap_partial_vdc.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { Theron_V1_VdcDevice *vdc; } Ports;
static bool port_read(void *ctx,uint32_t a,uint8_t *v)
{ Ports *p=ctx; return a>=0x1fe002u && a<=0x1fe003u && theron_v1_vdc_device_read_vrr(p->vdc,a&3u,v); }
static bool port_write(void *ctx,uint32_t a,uint8_t v)
{
    Ports *p=ctx; if (a<0x1fe000u || a>0x1fe003u) return false;
    (void)theron_v1_vdc_device_write(p->vdc,a&3u,v,NULL); return true;
}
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
    TheronV1NativeSceneTileCursorSource s,save;
    assert(theron_v1_native_scene_tile_cursor_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_tile_cursor_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); free(track);
    static uint8_t ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    static Theron_V1_VdcDevice dev,refdev;
    const uint8_t cursors[]={0,199,200,255},steps[]={0,1,7,0xf8,0xff};
    for (unsigned rows=0;rows<8;++rows) for (unsigned mask=0;mask<2;++mask)
    for (unsigned j=0;j<sizeof cursors;++j) for (unsigned k=0;k<sizeof steps;++k) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u+0x71au,s.cursor,sizeof s.cursor);
        memcpy(cd+8192u+0x612u,s.empty,sizeof s.empty);
        memcpy(cd+8192u+0xa98u,s.partial,sizeof s.partial);
        for (unsigned i=0;i<8192;++i) cd[8u*8192u+i]=(uint8_t)(i*13u+7u);
        ram[0x21]=0x20; ram[0x22]=0x10; ram[0x24]=rows; ram[0x92]=rows;
        ram[0x94]=0x20; ram[0x95]=0; ram[0x9b]=mask;
        ram[0x20]=cursors[j]; ram[0x96]=steps[k]; ram[0xa0]=0x10; ram[0xa1]=0x22;
        ram[0x1df]=0x24; ram[0x1e0]=0xc5;
        for (unsigned i=0;i<40;++i) ram[0x62+i]=(uint8_t)(i*7u);
        memcpy(rr,ram,sizeof ram); memcpy(rc,cd,sizeof cd); memcpy(rb,backup,sizeof backup);
        theron_v1_vdc_device_init(&dev); theron_v1_vdc_device_init(&refdev);
        for (unsigned i=0;i<sizeof dev.vram;++i) dev.vram[i]=refdev.vram[i]=(uint8_t)(i*3u);
        Ports ports={&dev},rp={&refdev};
        TheronV1SceneColdBusStorage st={.main_ram=ram,.main_size=sizeof ram,
            .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
            .read_other=port_read,.write_other=port_write,.other_context=&ports};
        TheronV1SceneColdBusStorage rst={.main_ram=rr,.main_size=sizeof rr,
            .cd_ram=rc,.cd_size=sizeof rc,.backup_ram=rb,.backup_size=sizeof rb,
            .read_other=port_read,.write_other=port_write,.other_context=&rp};
        uint8_t mpr[]={0xff,0xf8,0x68,0x69,0x6a,0x70,0x69,0};
        TheronV1SceneColdMappedBus bus,ref;
        assert(theron_v1_scene_cold_bus_bind(&bus,&st,mpr,false));
        assert(theron_v1_scene_cold_bus_bind(&ref,&rst,mpr,false));
        TheronV1BitmapBlockBus flat={.context=&ref,.read=rd,.write=wr};
        if (rows) assert(theron_v1_bitmap_partial_to_vdc(&refdev,&flat));
        unsigned y=rr[0x20];
        if (y>=200) { unsigned p=(rr[0xa0]|((unsigned)rr[0xa1]<<8))+y;
            rr[0xa0]=(uint8_t)p; rr[0xa1]=(uint8_t)(p>>8); rr[0x20]=0; }
        uint16_t dest=(uint16_t)((rr[0x21]|((unsigned)rr[0x22]<<8))+(int8_t)rr[0x96]);
        rr[0x21]=(uint8_t)dest; rr[0x22]=(uint8_t)(dest>>8);
        TheronV1ColdCpu cpu={.pc=0xc71a,.sp=0xde};
        unsigned n=0,cycles=0;
        TheronV1NativeTileCursorResult r=THERON_NATIVE_TILE_CURSOR_STEP;
        while (r==THERON_NATIVE_TILE_CURSOR_STEP && n++<1000)
            r=theron_v1_native_scene_tile_cursor_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_TILE_CURSOR_RETURN && cpu.pc==0xc525 && cpu.sp==0xe0);
        assert(!memcmp(dev.vram,refdev.vram,sizeof dev.vram));
        assert(!memcmp(ram+0x20,rr+0x20,4) && !memcmp(ram+0xa0,rr+0xa0,2));
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene tile cursor"); return 0;
}
