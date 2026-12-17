#include "theron_v1_native_scene_vdc_kernel.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include "theron_v1_vdc_device.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { Theron_V1_VdcDevice *vdc; unsigned reads,writes; } Ports;
static bool port_read(void *ctx,uint32_t a,uint8_t *v)
{
    Ports *p=ctx; if (a<0x1fe002u || a>0x1fe003u) return false;
    ++p->reads; return theron_v1_vdc_device_read_vrr(p->vdc,(uint8_t)(a&3u),v);
}
static bool port_write(void *ctx,uint32_t a,uint8_t v)
{
    Ports *p=ctx; if (a<0x1fe000u || a>0x1fe003u) return false;
    ++p->writes; (void)theron_v1_vdc_device_write(p->vdc,(uint8_t)(a&3u),v,NULL); return true;
}
static uint8_t rd(TheronV1SceneColdMappedBus *b,uint16_t a)
{ uint8_t v=0; assert(theron_v1_scene_cold_bus_read(b,a,&v)); return v; }
static void wr(TheronV1SceneColdMappedBus *b,uint16_t a,uint8_t v)
{ assert(theron_v1_scene_cold_bus_write(b,a,v)); }
static void port(Theron_V1_VdcDevice *d,uint8_t p,uint8_t v)
{ (void)theron_v1_vdc_device_write(d,p,v,NULL); }
static void address(Theron_V1_VdcDevice *d,uint8_t reg,uint16_t a)
{ port(d,0,reg); port(d,2,(uint8_t)a); port(d,3,(uint8_t)(a>>8)); }
/* Independent reference for the unrolled lookup/masked transfer. */
static void reference(TheronV1SceneColdMappedBus *b,Theron_V1_VdcDevice *d,
    unsigned rows,bool masked,bool flip)
{
    uint8_t lo=(uint8_t)(rd(b,0x2021)+rows),hi=rd(b,0x2022);
    uint16_t dest=(uint16_t)(lo|((unsigned)hi<<8));
    address(d,1,dest); address(d,0,dest); port(d,0,2);
    wr(b,0x2099,(uint8_t)(lo+8)); wr(b,0x209a,hi);
    if (masked && flip) for (unsigned i=0;i<8;++i)
        wr(b,(uint16_t)(0x2082+i),rd(b,(uint16_t)(0xa000+rd(b,(uint16_t)(0x2082+i)))));
    for (unsigned half=0;half<2;++half) {
        if (half) {
            uint16_t next=(uint16_t)((hi<<8)|(uint8_t)(lo+8));
            if (masked) address(d,1,next);
            address(d,0,next); port(d,0,2);
        }
        for (unsigned x=0;x<8-rows;++x) for (unsigned high=0;high<2;++high) {
            uint8_t old=0;
            if (masked) {
                assert(theron_v1_vdc_device_read_vrr(d,(uint8_t)(2+high),&old));
                old&=rd(b,(uint16_t)(0x2082+x));
            }
            uint8_t index=rd(b,(uint16_t)(0x2062+16*half+8*high+x));
            port(d,(uint8_t)(2+high),(uint8_t)(old|rd(b,(uint16_t)(0xa000+index))));
        }
    }
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneVdcKernelSource s,save;
    assert(theron_v1_native_scene_vdc_kernel_read(track,(size_t)len,md5,&s));
    save=s; track[0]^=1;
    assert(!theron_v1_native_scene_vdc_kernel_read(track,(size_t)len,md5,&s));
    assert(!memcmp(&s,&save,sizeof s)); track[0]^=1;
    static uint8_t bank[8192],ram[8192],cd[262144],backup[2048],rr[8192],rc[262144],rb[2048];
    assert(scene_media_copy_user(track,(size_t)len,md5,
        (scene_media_jp(md5)?0x81800u:0x82000u)+8192u,bank,sizeof bank)); free(track);
    static Theron_V1_VdcDevice device,refdev;
    for (unsigned rows=0;rows<8;++rows) for (unsigned masked=0;masked<2;++masked)
    for (unsigned flip=0;flip<2;++flip) {
        memset(ram,0,sizeof ram); memset(cd,0,sizeof cd); memset(backup,0,sizeof backup);
        memcpy(cd+8192u,bank,sizeof bank);
        for (unsigned i=0;i<8192;++i) cd[8u*8192u+i]=(uint8_t)(i*13u+7u);
        ram[0x21]=0x20; ram[0x22]=0x10; ram[0x92]=(uint8_t)rows;
        ram[0x9b]=(uint8_t)masked; ram[0x27]=(uint8_t)flip;
        ram[0x99]=(uint8_t)(0x28+rows); ram[0x9a]=0x10;
        for (unsigned i=0;i<40;++i) ram[0x62+i]=(uint8_t)(i*7u);
        memcpy(rr,ram,sizeof ram); memcpy(rc,cd,sizeof cd); memcpy(rb,backup,sizeof backup);
        theron_v1_vdc_device_init(&device); theron_v1_vdc_device_init(&refdev);
        Ports ports={.vdc=&device},rp={.vdc=&refdev};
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
        static const uint16_t from[]={0xc748,0xc750,0xc876,0xc87e,0xc946,0xc94e,0xca0e,0xca16};
        static const uint16_t to[]={0xc715,0xc716,0xc874,0xc875,0xc718,0xc719,0xca0c,0xca0d};
        for (unsigned i=0;i<8;++i) {
            uint8_t v=rd(&bus,(uint16_t)(from[i]+rows));
            wr(&bus,to[i],v); wr(&ref,to[i],v);
        }
        uint16_t dest=(uint16_t)(0x1020u+rows);
        address(&device,1,dest); address(&device,0,dest); port(&device,0,2);
        reference(&ref,&refdev,rows,masked,flip);
        TheronV1ColdCpu cpu={.pc=0xc70d,.sp=0xe0};
        unsigned steps=0,cycles=0;
        TheronV1NativeVdcKernelResult r=THERON_NATIVE_VDC_KERNEL_STEP;
        while (r==THERON_NATIVE_VDC_KERNEL_STEP && steps++<2000)
            r=theron_v1_native_scene_vdc_kernel_step(&s,&bus,&cpu,&cycles);
        assert(r==THERON_NATIVE_VDC_KERNEL_DONE && cpu.pc==0xc71a && cpu.sp==0xe0);
        assert(!memcmp(device.vram,refdev.vram,sizeof device.vram));
        assert(ram[0x99]==rr[0x99] && ram[0x9a]==rr[0x9a]);
    }
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned i=0;i<2;++i) if (paths[i]) { run(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: native scene VDC kernel"); return 0;
}
