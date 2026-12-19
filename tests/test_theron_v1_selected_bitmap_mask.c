#include "theron_v1_selected_bitmap_mask.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { unsigned count; uint32_t addr[40]; uint8_t value[40]; } Writes;
static bool write_port(void *ctx,uint32_t a,uint8_t v)
{
    Writes *w=ctx; assert(w->count<40);
    w->addr[w->count]=a; w->value[w->count++]=v; return true;
}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static void put(uint8_t *r,unsigned o,uint16_t v)
{ r[o]=(uint8_t)v; r[o+1]=(uint8_t)(v>>8); }
static void run(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len),*cd=calloc(1,262144),*ram=calloc(1,8192);
    uint8_t backup[2048]={0}; assert(track && cd && ram);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1SelectedBitmapSource s;
    assert(theron_v1_selected_bitmap_read(track,(size_t)len,md5,&s));
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned bank=0;bank<9;bank++)
        assert(scene_media_copy_user(track,(size_t)len,md5,base+bank*8192u,
            cd+bank*8192u,8192));
    free(track);
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0};
    Writes writes={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,
        NULL,0,NULL,write_port,&writes};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    cd[0x36]=jp?0x4a:0x50;
    put(ram,0x1de,jp?0xb95a:0xb9dd);
    put(ram,0x1e0,jp?0xc800:0xc80e);
    put(ram,0x1e2,jp?0x4621:0x4627); ram[0x1e4]=0x6b;
    put(ram,0x1e5,jp?0x492b:0x4931);
    put(ram,0x1e7,jp?0x4621:0x4627); ram[0x1e9]=0x6b;
    put(ram,0x1ea,jp?0xc7e9:0xc7f7);
    put(ram,0x1ec,jp?0x4577:0x457d);
    put(ram,0x1ee,jp?0x4621:0x4627); ram[0x1f0]=0x6a;
    put(ram,0x1f1,jp?0xce0b:0xce1e); put(ram,0x1f3,jp?0x4577:0x457d);
    put(ram,0x1f5,jp?0xcca9:0xccbc); put(ram,0x1f7,jp?0x4577:0x457d);
    put(ram,0x1f9,jp?0x4621:0x4627); ram[0x1fb]=0x69;
    put(ram,0x1fc,jp?0x4204:0x4207); put(ram,0x1fe,0x403f);
    ram[1]=jp?0:0x0e; ram[2]=0xc8; ram[0xb1]=1; ram[0xad]=1;
    ram[0xb4]=0x34; ram[0xb5]=0x12;
    for (unsigned i=0;i<32;i++) ram[0x62+i]=(uint8_t)(0x80+i);
    TheronV1ColdCpu cpu={jp?0xb9cd:0xba50,0x44,0,0,0,0xdd};
    unsigned cycles=0;
    unsigned off=8u*8192u+((jp?0xb9cdu:0xba50u)&8191u);
    for (unsigned i=0;i<56;i++) {
        cd[off+i]^=1; assert(!theron_v1_selected_bitmap_mask_step(&s,&bus,&cpu,&cycles));
        cd[off+i]^=1;
    }
    for (unsigned i=0x1de;i<=0x1fe;i++) {
        if (i==0x1e0 || i==0x1e1) continue;
        ram[i]^=1; assert(!theron_v1_selected_bitmap_mask_step(&s,&bus,&cpu,&cycles));
        ram[i]^=1;
    }
    unsigned count=0;
    while(cpu.pc!=(jp?0xba05:0xba88) && count++<30)
        assert(theron_v1_selected_bitmap_mask_step(&s,&bus,&cpu,&cycles) && cycles);
    assert(count<30 && cpu.sp==0xdb && ram[0x1dc]==(jp?0xef:0x72) &&
        ram[0x1dd]==(jp?0xb9:0xba));
    /* The separately owned pixel writer returns through the real pushed BSR
     * frame. This focused test supplies only that return boundary. */
    cpu.pc=(uint16_t)(((unsigned)ram[0x1dd]<<8|ram[0x1dc])+1u);
    cpu.sp+=2;
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    uint8_t control=0;
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1NativeLoadedTia transfer={0};
    count=0;
    while(cpu.pc!=(jp?0xb95b:0xb9de) && count++<15) {
        uint16_t start=jp?0xb9cd:0xba50;
        unsigned delta=(uint16_t)(cpu.pc-start);
        if (delta==38 || delta==47) {
            assert(!theron_v1_selected_bitmap_transfer_begin(&s,&transfer,&bus,&cpu,4));
            assert(theron_v1_selected_bitmap_transfer_begin(&s,&transfer,&bus,&cpu,3));
            TheronV1NativeTiaResult r;
            do { r=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,1000); }
            while(r==THERON_NATIVE_TIA_STEP || r==THERON_NATIVE_TIA_FRAME);
            assert(r==THERON_NATIVE_TIA_DONE);
        } else assert(theron_v1_selected_bitmap_mask_step(&s,&bus,&cpu,&cycles) && cycles);
    }
    assert(count<15 && cpu.sp==0xdf && writes.count==36);
    assert(writes.addr[0]==0x1fe000 && writes.value[0]==0);
    assert(writes.addr[1]==0x1fe002 && writes.value[1]==0x34);
    assert(writes.addr[2]==0x1fe003 && writes.value[2]==0x12);
    assert(writes.addr[3]==0x1fe000 && writes.value[3]==2);
    for (unsigned i=0;i<32;i++) assert(writes.addr[4+i]==0x1fe002u+(i&1u) &&
        writes.value[4+i]==(uint8_t)(0x80+i));
    free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    run(jp,THERON_TRACK02_MD5_JP_BIN,true);
    run(us,THERON_TRACK02_MD5_US_BIN,false); return 0;
}
