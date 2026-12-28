#include "theron_v1_selected_bitmap_tail.h"
#include "theron_v1_selected_source_match.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
    TheronV1SelectedBitmapSource s; TheronV1SelectedRectAddressSource r;
    assert(theron_v1_selected_bitmap_read(track,(size_t)len,md5,&s));
    assert(theron_v1_selected_rect_address_read(track,(size_t)len,md5,&r));
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned bank=0;bank<9;bank++)
        assert(scene_media_copy_user(track,(size_t)len,md5,base+bank*8192u,
            cd+bank*8192u,8192));
    free(track);
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    cd[0x36]=jp?0x4a:0x50;
    put(ram,0x1e0,0x1234);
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
    ram[1]=jp?0:0x0e; ram[2]=0xc8;
    TheronV1ColdCpu cpu={jp?0xb95b:0xb9de,0,0,0,0,0xdf}; unsigned cycles=0;
    unsigned off=8u*8192u+((jp?0xb95bu:0xb9deu)&8191u);
    for (unsigned i=0;i<54;i++) {
        cd[off+i]^=1; assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        cd[off+i]^=1;
    }
    for (unsigned i=0x1e2;i<=0x1fe;i++) {
        ram[i]^=1; assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        ram[i]^=1;
    }
    /* Both code and stack comparisons must honor byte validity even
     * when the backing bytes still match. No cached match may survive. */
    TheronV1ColdMemoryValidity validity;
    memset(&validity,0xff,sizeof validity);
    bus.validity=&validity;
    unsigned code_base=(jp?0xb95bu:0xb9deu)&8191u;
    unsigned helper_base=(jp?0x59a3u:0x59a5u)&8191u;
    for (unsigned i=0;i<54u;i++) {
        unsigned index=8u*8192u+code_base+i;
        validity.cd_known[index>>3]&=(uint8_t)~(1u<<(index&7u));
        assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        validity.cd_known[index>>3]|=(uint8_t)(1u<<(index&7u));
    }
    for (unsigned i=0;i<21u;i++) {
        unsigned index=helper_base+i;
        validity.cd_known[index>>3]&=(uint8_t)~(1u<<(index&7u));
        assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        validity.cd_known[index>>3]|=(uint8_t)(1u<<(index&7u));
    }
    for (unsigned i=0;i<30u;i++) {
        unsigned index=0x1e2u+i;
        validity.main_known[index>>3]&=(uint8_t)~(1u<<(index&7u));
        assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        validity.main_known[index>>3]|=(uint8_t)(1u<<(index&7u));
    }
    /* An unrelated unknown byte does not invalidate this source. */
    validity.cd_known[0]&=(uint8_t)~1u;
    TheronV1ColdCpu probe=cpu;
    assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&probe,&cycles));
    /* A source span crossing an MPR boundary uses the mapped bus. */
    uint8_t span[16];
    for (unsigned i=0;i<sizeof span;i++)
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0xbff8u+i),&span[i]));
    assert(selected_source_matches(&bus,0xbff8u,span,sizeof span));
    for (unsigned i=0;i<sizeof span;i++) {
        unsigned index=i<8u ? 8u*8192u+8192u-8u+i : 3u*8192u+i-8u;
        validity.cd_known[index>>3]&=(uint8_t)~(1u<<(index&7u));
        assert(!selected_source_matches(&bus,0xbff8u,span,sizeof span));
        validity.cd_known[index>>3]|=(uint8_t)(1u<<(index&7u));
    }
    assert(!selected_source_matches(&bus,0xfff8u,span,sizeof span));
    bus.validity=NULL;
    /* Force the horizontal carry path, exercise its direct JSR helper,
     * then return to the pixel BSR boundary. */
    ram[0xad]=8; ram[0xb1]=1;
    unsigned count=0;
    while(cpu.pc!=(jp?0xb959:0xb9dc) && count++<60)
        assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles);
    assert(count<60 && cpu.sp==0xdf && ram[0xad]==1 && ram[0xb1]==0);
    /* Force the vertical carry path and its direct arithmetic JSR. */
    cpu=(TheronV1ColdCpu){jp?0xb970:0xb9f3,0,0,0,0,0xdf};
    ram[0xb8]=8; ram[0xba]=1; count=0;
    while(cpu.pc!=(jp?0xb948:0xb9cb) && count++<60)
        assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles);
    assert(count<60 && cpu.sp==0xdf && ram[0xb8]==1 && ram[0xba]==0);
    /* Empty vertical span enters the source's TII and inline return. */
    cpu=(TheronV1ColdCpu){jp?0xb970:0xb9f3,0,0,0,0,0xdf};
    ram[0xb8]=0; ram[0xba]=0;
    unsigned src=jp?0xf2c:0xf09;
    for (unsigned i=0;i<21;i++) ram[src+i]=(uint8_t)(0x40+i);
    count=0;
    while(cpu.pc!=(jp?0xb985:0xba08) && count++<20)
        assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles);
    assert(count<20 && cpu.sp==0xdf);
    TheronV1NativeLoadedTia transfer={0};
    assert(theron_v1_selected_bitmap_zero_begin(&s,&transfer,&bus,&cpu,3));
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    uint8_t control=0;
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1NativeTiaResult result;
    do { result=theron_v1_native_loaded_tia_step(&transfer,&bus,&cpu,&clock,1000); }
    while(result==THERON_NATIVE_TIA_STEP || result==THERON_NATIVE_TIA_FRAME);
    assert(result==THERON_NATIVE_TIA_DONE && line.master.elapsed_master==429);
    assert(!memcmp(ram+0xa7,ram+src,21) && cpu.sp==0xdf);
    count=0;
    while(cpu.pc!=(jp?0xc806:0xc814) && count++<25)
        assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles);
    assert(count<25 && cpu.sp==0xe1 && ram[1]==0x34 && ram[2]==0x12);
    /* The inline return lands on RTS, not the preceding PLP. Its far
     * trampoline frame is distinct from the scene-main-init mapping. */
    unsigned rts=3u*8192u+((jp?0xc806u:0xc814u)&8191u);
    cd[rts]^=1; assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
    cd[rts]^=1;
    ram[0x1e2]^=1; assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
    ram[0x1e2]^=1;
    bus.mpr[6]=0x6e; assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
    bus.mpr[6]=0x6b;
    assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles==7);
    assert(cpu.pc==(jp?0x4622:0x4628) && cpu.sp==0xe3);
    if (jp) {
        /* Captured JP frame after INC $02 in the $4BFF inline helper.
         * Code remains backed by the authenticated Track 02 image. */
        bus.mpr[3]=0x6d; bus.mpr[6]=0x69;
        const uint8_t stack[]={0x00,0x00,0xff,0x6e,0x4b,0x21,0x46,0x6a,
            0x47,0xc6,0xad,0xc6,0xac,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,
            0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        memcpy(ram+0x1e1,stack,sizeof stack);
        ram[1]=0xff; ram[2]=0x4c; ram[3]=0x05; ram[4]=0xb9;
        cpu=(TheronV1ColdCpu){0x59ac,0x05,0x10,0x00,0x01,0xe0};
        ram[0x1e3]^=1;
        assert(!theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles));
        ram[0x1e3]^=1;
        unsigned steps=0;
        while(cpu.pc!=0x4c05 && steps++<8)
            assert(theron_v1_selected_bitmap_tail_step(&r,&s,&bus,&cpu,&cycles) && cycles);
        assert(steps==7 && cpu.sp==0xe2 && ram[1]==0 && ram[2]==0);
    }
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
