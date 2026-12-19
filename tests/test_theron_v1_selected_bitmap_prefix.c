#include "theron_v1_selected_bitmap_prefix.h"
#include "theron_v1_selected_rect_address.h"
#include "theron_v1_selected_pixel.h"
#include "theron_v1_startup_c7_prefix.h"
#include "theron_v1_vdc_device.h"
#include "theron_v1_scene_media_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"line %d: %s\n",__LINE__,#x); goto done; } } while (0)
static void put(uint8_t *ram,unsigned offset,uint16_t v)
{ ram[offset]=(uint8_t)v; ram[offset+1]=(uint8_t)(v>>8); }
static bool vread(void *ctx,uint32_t a,uint8_t *v)
{ return a>=0x1fe000u && a<=0x1fe003u &&
    theron_v1_vdc_device_read_vrr(ctx,(uint8_t)a,v); }
static bool vwrite(void *ctx,uint32_t a,uint8_t v)
{
    if (a<0x1fe000u || a>0x1fe003u) return false;
    (void)theron_v1_vdc_device_write(ctx,(uint8_t)a,v,NULL); return true;
}
typedef struct {
    TheronV1HostLineClock *line;
    unsigned count,ratio;
    uint64_t start;
    uint8_t bytes[32];
} TimedVdc;
static bool timed_read(void *ctx,uint32_t a,uint8_t *v)
{
    TimedVdc *t=ctx;
    if (a!=0x1fe002u+(t->count&1u) || t->count>=32u ||
        t->line->master.elapsed_master!=t->start+(24u+7u*t->count)*t->ratio)
        return false;
    *v=t->bytes[t->count++]; return true;
}
static bool timed_write(void *ctx,uint32_t a,uint8_t v)
{
    TimedVdc *t=ctx;
    if (a!=0x1fe002u+(t->count&1u) || t->count>=32u ||
        t->line->master.elapsed_master!=t->start+(24u+7u*t->count)*t->ratio)
        return false;
    t->bytes[t->count++]=v; return true;
}
static bool scan_timed(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool run_pixel_transfer(TheronV1SelectedPixelSource *source,
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu *cpu,unsigned expected)
{
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice vdc;
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc);
    if (!theron_v1_vdc_display_frame_begin(&display,&vdc) ||
        !theron_v1_adpcm_schedule_init(&audio,44100) ||
        !theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan_timed,NULL) ||
        !theron_v1_host_audio_clock_bind(&clock,&line,&audio)) return false;
    TheronV1NativeLoadedTia t={0};
    if (!theron_v1_selected_pixel_transfer_begin(&t,source,bus,cpu,3)) {
        fprintf(stderr,"pixel transfer begin failed pc=%04x sp=%02x p=%02x\n",cpu->pc,cpu->sp,cpu->p);
        return false;
    }
    while (t.active) {
        TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(&t,bus,cpu,&clock,1000);
        if (r==THERON_NATIVE_TIA_ERROR || r==THERON_NATIVE_TIA_FRAME) {
            fprintf(stderr,"pixel transfer step failed r=%d phase=%u index=%u\n",r,t.phase,t.index);
            return false;
        }
    }
    if (line.master.elapsed_master!=3u*expected)
        fprintf(stderr,"pixel transfer time=%llu expected=%u\n",(unsigned long long)line.master.elapsed_master,3u*expected);
    return line.master.elapsed_master==3u*expected;
}
static bool check_timed(TheronV1SelectedPixelSource *source,
    TheronV1SceneColdMappedBus *bus,TheronV1ColdCpu cpu,uint8_t *ram,bool jp)
{
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice vdc;
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc);
    if (!theron_v1_vdc_display_frame_begin(&display,&vdc) ||
        !theron_v1_adpcm_schedule_init(&audio,44100) ||
        !theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan_timed,NULL) ||
        !theron_v1_host_audio_clock_bind(&clock,&line,&audio)) return false;
    uint64_t used=0, pre=262u*1365u-30u;
    if (theron_v1_host_audio_clock_advance(&clock,pre,1000,&used)!=THERON_V1_CLOCK_BRIDGE_ADVANCED ||
        used!=pre) return false;
    unsigned frames=0;
    for (unsigned ratio=3;ratio<=12;ratio+=9) for (unsigned read=0;read<2;read++) {
        TimedVdc dev={.line=&line,.ratio=ratio,.start=line.master.elapsed_master};
        for (unsigned i=0;i<32;i++) dev.bytes[i]=(uint8_t)(i+0x40u);
        bus->storage.read_other=timed_read; bus->storage.write_other=timed_write;
        bus->storage.other_context=&dev;
        put(ram,0x1de,jp?0xb95a:0xb9dd); cpu.p=0;
        cpu.pc=(uint16_t)((read?0xb9c5u:0xb9bcu)+(jp?0u:0x83u)); cpu.sp=0xdd;
        ram[0xb4]=0x12; ram[0xb5]=0x34;
        TheronV1NativeLoadedTia t={0};
        /* Reject altered instructions and caller state before clock or bus effects. */
        size_t code=8u*8192u+(cpu.pc&8191u);
        uint64_t before=line.master.elapsed_master;
        for (unsigned j=0;j<7;j++) {
            bus->storage.cd_ram[code+j]^=1u;
            bool accepted=theron_v1_selected_pixel_transfer_begin(&t,source,bus,&cpu,ratio);
            bus->storage.cd_ram[code+j]^=1u;
            if (accepted || t.active || line.master.elapsed_master!=before) return false;
        }
        ram[0x1de]^=1u;
        bool accepted=theron_v1_selected_pixel_transfer_begin(&t,source,bus,&cpu,ratio);
        ram[0x1de]^=1u;
        if (accepted || t.active) return false;
        if (!theron_v1_selected_pixel_transfer_begin(&t,source,bus,&cpu,ratio)) return false;
        while (t.active) {
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(&t,bus,&cpu,&clock,32);
            if (r==THERON_NATIVE_TIA_ERROR) return false;
            if (r==THERON_NATIVE_TIA_FRAME) {
                ++frames;
                if (!theron_v1_host_audio_clock_next_frame(&clock)) return false;
                int16_t samples[512];
                while (audio.pending) if (!theron_v1_adpcm_schedule_mix(&audio,samples,256)) return false;
            }
        }
        unsigned len=read?32u:2u;
        if (dev.count!=len || line.master.elapsed_master!=dev.start+(17u+7u*len)*ratio ||
            cpu.pc!=(uint16_t)((read?0xb9ccu:0xb9c3u)+(jp?0u:0x83u)) || cpu.sp!=0xdd)
            return false;
        if (read) { if (memcmp(ram+0x62,dev.bytes,32)) return false; }
        else if (dev.bytes[0]!=0x12 || dev.bytes[1]!=0x34) return false;
    }
    return frames>0;
}
static bool check_c7_transfer(const uint8_t *track,size_t n,const char *md5,bool jp,
    TheronV1SceneColdMappedBus *bus,uint8_t *ram)
{
    TheronV1StartupC7PrefixSource source={0};
    if (!theron_v1_startup_c7_prefix_read(track,n,md5,&source)) return false;
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice vdc;
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc);
    if (!theron_v1_vdc_display_frame_begin(&display,&vdc) ||
        !theron_v1_adpcm_schedule_init(&audio,44100) ||
        !theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan_timed,NULL) ||
        !theron_v1_host_audio_clock_bind(&clock,&line,&audio)) return false;
    uint64_t used=0, pre=262u*1365u-30u;
    if (theron_v1_host_audio_clock_advance(&clock,pre,1000,&used)!=THERON_V1_CLOCK_BRIDGE_ADVANCED ||
        used!=pre) return false;
    put(ram,0x1e5,jp?0x4935:0x493b);
    /* Outer selected frame at $21E7..$21FF was established by run(). */
    uint8_t expected[21];
    for (unsigned i=0;i<21;i++) expected[i]=ram[0xa7+i]=(uint8_t)(0x50u+i);
    unsigned frames=0;
    for (unsigned ratio=3;ratio<=12;ratio+=9) {
        TheronV1ColdCpu cpu={jp?0xba4a:0xbacd,0x55,0x12,0x34,1,0xe4};
        TheronV1NativeLoadedTia t={0};
        bus->mpr[5]=0x70;
        put(ram,0x1e5,jp?0x4935:0x493b);
        ram[0x1e5]^=1;
        if (theron_v1_startup_c7_transfer_begin(&t,&source,bus,&cpu,ratio)) return false;
        ram[0x1e5]^=1;
        if (!theron_v1_startup_c7_transfer_begin(&t,&source,bus,&cpu,ratio)) return false;
        uint64_t start=line.master.elapsed_master;
        while (t.active) {
            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(&t,bus,&cpu,&clock,32);
            if (r==THERON_NATIVE_TIA_ERROR) return false;
            if (r==THERON_NATIVE_TIA_FRAME) {
                ++frames;
                if (!theron_v1_host_audio_clock_next_frame(&clock)) return false;
                int16_t samples[512];
                while (audio.pending) if (!theron_v1_adpcm_schedule_mix(&audio,samples,256)) return false;
            }
        }
        if (line.master.elapsed_master!=start+143u*ratio || cpu.pc!=(jp?0xba51u:0xbad4u) ||
            cpu.sp!=0xe4 || cpu.a!=0x55 || cpu.x!=0x12 || cpu.y!=0x34 ||
            memcmp(ram+(jp?0xf2cu:0xf09u),expected,21)) return false;
    }
    return frames>0;
}
static bool run(const char *path,const char *md5,bool jp)
{
    bool ok=false;
    FILE *f=fopen(path,"rb"); uint8_t *track=NULL,*cd=NULL,*ram=NULL;
    uint8_t backup[2048]={0};
    CHECK(f && !fseek(f,0,SEEK_END)); long n=ftell(f);
    CHECK(n>0 && !fseek(f,0,SEEK_SET));
    track=malloc((size_t)n); cd=calloc(1,262144); ram=calloc(1,8192);
    CHECK(track && cd && ram && fread(track,1,(size_t)n,f)==(size_t)n);
    fclose(f); f=NULL;
    TheronV1SelectedBitmapSource source;
    CHECK(theron_v1_selected_bitmap_read(track,(size_t)n,md5,&source));
    size_t base=jp?0x81800u:0x82000u;
    for (unsigned bank=0;bank<9;bank++)
        CHECK(scene_media_copy_user(track,(size_t)n,md5,base+bank*8192u,
            cd+bank*8192u,8192));
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x75,0x70,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    TheronV1SceneColdMappedBus bus;
    CHECK(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    cd[0x36]=jp?0x4a:0x50;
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
    ram[1]=0x34; ram[2]=0x12;
    for (unsigned i=0;i<21;i++) ram[0xa7+i]=(uint8_t)(i+0x40);
    CHECK(check_c7_transfer(track,(size_t)n,md5,jp,&bus,ram));
    for (unsigned i=0;i<21;i++) ram[0xa7+i]=(uint8_t)(i+0x40);
    put(ram,0x1e2,jp?0x4621:0x4627); ram[0x1e4]=0x6b;
    put(ram,0x1e5,jp?0x492b:0x4931);
    TheronV1ColdCpu cpu={jp?0xb920:0xb9a3,8,0x13,8,0,0xdf};
    unsigned cycles=0;
    for (unsigned i=0x1e2;i<=0x1fe;i++) {
        ram[i]^=1; CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles));
        ram[i]^=1;
    }
    bus.mpr[5]=0x71;
    CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles)); bus.mpr[5]=0x70;
    unsigned surf=8*8192+((jp?0xb920:0xb9a3)&8191);
    cd[surf]^=1; CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles)); cd[surf]^=1;
    CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles==143 &&
        cpu.pc==(jp?0xb927:0xb9aa) && cpu.sp==0xdf && cpu.a==8 && cpu.x==0x13 && cpu.y==8);
    CHECK(!memcmp(ram+0xa7,ram+0xf2c,21));
    CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles==7 &&
        cpu.pc==(jp?0x5981:0x5983) && cpu.sp==0xdd);
    unsigned count=0;
    while(cpu.pc!=(jp?0xb92a:0xb9ad) && count++<30)
        CHECK(theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles) && cycles>0);
    CHECK(count<30 && cpu.sp==0xdf && ram[1]==(jp?0x00:0x0e) && ram[2]==0xc8 &&
        ram[0x1e0]==0x34 && ram[0x1e1]==0x12);
    CHECK(!theron_v1_selected_bitmap_step(&source,&bus,&cpu,&cycles));
    ram[7]=8;
    unsigned body=8u*8192u+((jp?0xb92au:0xb9adu)&8191u);
    unsigned rect=8u*8192u+((jp?0xb8c3u:0xb946u)&8191u);
    for (unsigned i=0;i<28;i++) {
        cd[body+i]^=1;
        CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
        cd[body+i]^=1;
        cd[rect+i]^=1;
        CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
        cd[rect+i]^=1;
    }
    count=0;
    while(cpu.pc!=(jp?0xb946:0xb9c9) && count++<60)
        CHECK(theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles) && cycles>0);
    CHECK(count<60 && cpu.sp==0xdf && ram[0xba]==0 && ram[0xb9]==0x60 &&
        ram[0xb8]==0x28 && ram[0xb6]==0x40);
    CHECK(!theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles));
    TheronV1SelectedRectAddressSource rect_source={0};
    CHECK(theron_v1_selected_rect_address_read(track,(size_t)n,md5,&rect_source));
    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
    TheronV1ColdCpu saved_cpu=cpu;
    const uint8_t xs[]={0,7,8,16,63,255},ys[]={0,8,16,24,7,255};
    for (unsigned k=0;k<sizeof xs;k++) {
        memcpy(ram,saved_ram,sizeof saved_ram); cpu=saved_cpu;
        ram[0xba]=xs[k]; ram[0xbb]=ys[k];
        unsigned addr=8u*8192u+((jp?0xb946u:0xb9c9u)&8191u);
        cd[addr]^=1; CHECK(!theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles)); cd[addr]^=1;
        ram[0x1e2]^=1; CHECK(!theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles)); ram[0x1e2]^=1;
        unsigned t=(jp?0x844u:0x84au)+ram[0xb6];
        unsigned initial=cd[t]|((unsigned)cd[t+1u]<<8);
        unsigned stride=ram[0xb2]|((unsigned)ram[0xb3]<<8);
        unsigned expected=(initial+(xs[k]>>3)*stride+(ys[k]>>3)*16u)&65535u;
        unsigned steps=0; bool saw_tii=false,saw_bsr=false;
        while(cpu.pc!=(jp?0xb9a1u:0xba24u) && steps++<2000) {
            uint16_t pc=cpu.pc;
            CHECK(theron_v1_selected_rect_address_step(&rect_source,&bus,&cpu,&cycles) && cycles);
            if(pc==(jp?0xb8f8u:0xb97bu)) { CHECK(cycles==29); saw_tii=true; }
            if(pc==(jp?0xb946u:0xb9c9u)) { CHECK(cycles==8 && cpu.sp==0xdd); saw_bsr=true; }
        }
        CHECK(steps<2000 && saw_tii && saw_bsr && cpu.sp==0xdd);
        CHECK((ram[0xaa]|((unsigned)ram[0xab]<<8))==expected);
        CHECK((ram[0xb4]|((unsigned)ram[0xb5]<<8))==expected);
        CHECK(ram[0xba]==(xs[k]&7u) && ram[0xbb]==(ys[k]&7u) &&
            ram[0xb1]==(ys[k]&7u) && ram[0xad]==ram[0xb9]);
        CHECK(ram[0x1de]==(jp?0x5a:0xdd) && ram[0x1df]==0xb9);
    }
    /* Zero width and height take distinct branches before the rectangle call. */
    unsigned data=3u*8192u+0x800u+(jp ? 0u : 0x0eu);
    uint8_t saved[3]; memcpy(saved,cd+data+3,3);
    for (unsigned zero=0;zero<2;zero++) {
        memcpy(ram,saved_ram,sizeof saved_ram);
        cpu=saved_cpu;
        cd[data+3]=0x40; cd[data+4]=zero ? 0x20 : 0;
        cd[data+5]=0;
        cpu.pc=jp?0xb92a:0xb9ad; cpu.sp=0xdf; cpu.p=0;
        uint16_t base=cpu.pc;
        unsigned branch=zero?20u:13u;
        uint16_t target=(uint16_t)(base+branch+2u+(int8_t)source.body[branch+1u]);
        count=0;
        while(cpu.pc!=target && count++<30)
            CHECK(theron_v1_selected_bitmap_body_step(&source,&bus,&cpu,&cycles) && cycles);
        CHECK(count<30 && cpu.sp==0xdf && (cpu.p&2u));
    }
    memcpy(cd+data+3,saved,3);
    TheronV1SelectedPixelSource pixel;
    CHECK(theron_v1_selected_pixel_read(track,(size_t)n,md5,&pixel));
    CHECK(check_timed(&pixel,&bus,saved_cpu,ram,jp));
    Theron_V1_VdcDevice vdc;
    theron_v1_vdc_device_init(&vdc);
    bus.storage.read_other=vread; bus.storage.write_other=vwrite;
    bus.storage.other_context=&vdc;
    memcpy(ram,saved_ram,sizeof saved_ram);
    cpu=saved_cpu; cpu.pc=jp?0xb9a1u:0xba24u; cpu.sp=0xddu;
    put(ram,0x1de,jp?0xb95a:0xb9dd);
    ram[0xb1]=0; ram[0xba]=0; ram[0xad]=8; ram[0xb8]=8; ram[0xa7]=0;
    unsigned px=8u*8192u+((jp?0xb9a1u:0xba24u)&8191u);
    cd[px]^=1; CHECK(!theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles)); cd[px]^=1;
    count=0; bool saw_tii=false,saw_tai=false,saw_cli=false;
    while(cpu.pc!=(jp?0xb9cdu:0xba50u) && count++<60) {
        uint16_t pc=cpu.pc;
        if (pc==(jp?0xb9bcu:0xba3fu) || pc==(jp?0xb9c5u:0xba48u)) {
            CHECK(!theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles));
            bool read=pc==(jp?0xb9c5u:0xba48u);
            CHECK(run_pixel_transfer(&pixel,&bus,&cpu,read?241u:31u));
            if (read) saw_tai=true; else saw_tii=true;
        } else CHECK(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles) && cycles);
        if(pc==(jp?0xb9ccu:0xba4fu)) { CHECK(cycles==2 && !(cpu.p&4u)); saw_cli=true; }
    }
    CHECK(count<60 && saw_tii && saw_tai && saw_cli && cpu.sp==0xdd && (ram[0xa7]&1));
    for(unsigned color=0;color<16;color++) {
        cpu=(TheronV1ColdCpu){jp?0xba05u:0xba88u,0,0,0,0,0xdb};
        put(ram,0x1dc,jp?0xb9ef:0xba72);
        put(ram,0x1de,jp?0xb95a:0xb9dd);
        ram[0xba]=0; ram[0xb8]=8; ram[0xb6]=(uint8_t)color;
        ram[0xb7]=(uint8_t)color; ram[0xa9]=0xff; ram[0xa8]=0;
        memset(ram+0x62,0x55,32);
        count=0;
        while(cpu.pc!=(jp?0xb9f0u:0xba73u) && count++<400)
            CHECK(theron_v1_selected_pixel_step(&pixel,&bus,&cpu,&cycles) && cycles);
        CHECK(count<400 && cpu.sp==0xdd);
        for(unsigned row=0;row<8;row++)
            for(unsigned bit=0;bit<4;bit++)
                CHECK(ram[0x62+2u*row+(bit&1u)+(bit>=2u?16u:0u)]==((color&(1u<<bit))?0xff:0));
    }
    ok=true;
done:
    if(f) fclose(f);
    free(track); free(cd); free(ram); return ok;
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp || !us) return 77;
    return run(jp,THERON_TRACK02_MD5_JP_BIN,true) &&
        run(us,THERON_TRACK02_MD5_US_BIN,false) ? 0 : 1;
}
