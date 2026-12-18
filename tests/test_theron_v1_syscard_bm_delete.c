#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t mainram[8192],cdram[THERON_COLD_BUS_CD_BYTES],ram[2048],before[2048];
typedef struct { unsigned status,speed; } Io;
static bool read_io(void *p,uint32_t a,uint8_t *v) {
    Io *q=p;
    if (a==0x1fe000) { *v=(q->status++ & 1u) ? 0x20 : 0; return true; }
    if (a==0x1ff803) { *v=0; return true; }
    return false;
}
static bool write_io(void *p,uint32_t a,uint8_t v) {
    (void)p;(void)v;
    return a==0x1ff807 || a==0x1fe000 || a==0x1fe002;
}
static bool speed(void *p,bool high) { Io *q=p; assert(high==(q->speed!=0)); ++q->speed; return true; }
static bool scan(void *p,TheronV1HostScanEvent e,unsigned line,int event) {
    (void)p;(void)e;(void)line;(void)event; return true;
}
static unsigned word(const uint8_t *p) { return p[0]|((unsigned)p[1]<<8); }
static void put(uint8_t *p,unsigned n) { p[0]=(uint8_t)n; p[1]=(uint8_t)(n>>8); }
static const unsigned sizes[]={24,28,32};
/* Test records have the source's 16-byte directory header. Names and data
 * are drawn from the verified original bootstrap, not embedded media. */
static void directory(const TheronV1SceneColdBootstrap *boot) {
    memset(ram,0,sizeof ram); memcpy(ram,"HUBM",4); put(ram+4,0x8800);
    unsigned at=16;
    for (unsigned r=0;r<3;r++) {
        unsigned n=sizes[r]; put(ram+at,n);
        memcpy(ram+at+4,boot->bytes+0x1ac+12*r,12);
        memcpy(ram+at+16,boot->bytes+0xec5,n-16);
        unsigned sum=0; for (unsigned i=4;i<n;i++) sum+=ram[at+i];
        put(ram+at+2,0u-sum); at+=n;
    }
    put(ram+6,0x8000+at); memcpy(before,ram,sizeof ram);
}
static void run(const TheronV1SceneColdBootstrap *boot,bool jp,bool game,unsigned which) {
    directory(boot);
    memset(mainram,0,sizeof mainram); memset(cdram,0,sizeof cdram);
    unsigned nameoff=game ? (jp ? 0x33c74 : 0x33c72) : 0x301ac;
    unsigned src=which<3 ? 0x1ac+12*which : 0x1ac+36;
    memcpy(cdram+nameoff,boot->bytes+src,12);
    for (unsigned i=0;i<3;i++) assert((memcmp(cdram+nameoff,ram+16+((i>0)?sizes[0]:0)+((i>1)?sizes[1]:0)+4,12)==0)==(i==which));
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    Io io={0};
    TheronV1SceneColdBusStorage storage={.main_ram=mainram,.main_size=sizeof mainram,
        .cd_ram=cdram,.cd_size=sizeof cdram,.backup_ram=ram,.backup_size=sizeof ram,
        .read_other=read_io,.write_other=write_io,.other_context=&io};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={.pc=0xe054,.a=0x2a,.p=0,.sp=0xe0};
    uint16_t frames_game[]={jp?0x7d0f:0x7d0d,jp?0x7e3e:0x7e3c,0x432a,0xba6c,0x42bc,0x429c,0x4d60};
    uint16_t frames_stage[]={0x4174,0x40e5,0x404f};
    const uint16_t *frames=game ? frames_game : frames_stage;
    unsigned nf=game ? 7 : 3;
    for (unsigned i=0;i<nf;i++) put(mainram+0x100+(uint8_t)(cpu.sp+1+2*i),frames[i]);
    uint8_t zp[]={game?(jp?0x74:0x72):0xac, game?0x7c:0x41,
        game?(jp?0x4b:0x49):0xc5,game?0x7e:0x4e,game?0x88:0x99,game?0:1,0,0};
    memcpy(mainram+0xf8,zp,8);
    TheronV1ColdCpu initial=cpu;
    TheronV1SceneColdHost host={.bus=bus,.cpu=cpu,.bound=true};
    TheronV1VdcDisplayClock video={0};
    Theron_V1_VdcDevice vdc;
    TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule audio={0};
    TheronV1HostAudioClockBridge bridge={0};
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc);
    assert(theron_v1_vdc_display_frame_begin(&video,&vdc));
    assert(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,scan,NULL));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    TheronV1ColdStage2Timed stage={.host=&host,.audio=&bridge,.bound=true,.service_wait=true};
    if (which==0) {
        /* Reject malformed directory bounds before touching CPU, mapping,
         * backup or work RAM. The valid directory is restored each time. */
        for (unsigned bad=0;bad<6;bad++) {
            if (bad==0) put(ram+16,15);
            if (bad==1) put(ram+16,0xffff);
            if (bad==2) put(ram+6,0x800f);
            if (bad==3) put(ram+4,0x8801);
            if (bad==4) ram[word(ram+6)-0x8000]=1;
            if (bad==5) mainram[0xf9]=0xff;
            uint8_t damaged[2048],work[8192];
            memcpy(damaged,ram,sizeof ram); memcpy(work,mainram,sizeof mainram);
            TheronV1NativeBmCoordinator rejected={0};
            assert(!theron_v1_native_bm_begin(&rejected,&stage,true,THERON_CPU_CLOCK_HIGH));
            assert(!memcmp(&host.cpu,&initial,sizeof initial) && !memcmp(host.bus.mpr,mpr,8) &&
                !host.bus.backup_enabled && !memcmp(ram,damaged,sizeof ram) &&
                !memcmp(mainram,work,sizeof mainram) && !io.speed);
            memcpy(ram,before,sizeof ram);
            if (bad==5) mainram[0xf9]=zp[1];
        }
    }
    TheronV1NativeBmCoordinator coord={0};
    assert(theron_v1_native_bm_begin(&coord,&stage,true,THERON_CPU_CLOCK_HIGH));
    TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
    TheronV1CpuIrqSample idle={0};
    unsigned steps=0;
    while ((result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_FRAME) && steps++<2000000) {
        if (result==THERON_NATIVE_BM_FRAME) assert(theron_v1_host_line_clock_next_frame(&line));
        result=theron_v1_native_bm_step(&coord,idle,speed,&io,100);
    }
    if (result!=THERON_NATIVE_BM_WAIT) fprintf(stderr,"delete failed %d pc %04x step %u\n",result,host.cpu.pc,steps);
    assert(result==THERON_NATIVE_BM_WAIT && !host.bus.backup_enabled && !memcmp(host.bus.mpr,mpr,8));
    cpu=host.cpu;
    TheronV1BmReadResult p=theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&cpu);
    for (unsigned i=0;i<4 && p!=THERON_BM_READ_RETURNED;i++)
        p=theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&cpu);
    assert(p==THERON_BM_READ_RETURNED && cpu.pc==(uint16_t)(frames[0]+1) &&
        cpu.sp==(uint8_t)(initial.sp+2) && cpu.a==(which<3?0:1) && !(cpu.p&4));
    assert(io.speed==2);
    if (which==3) assert(!memcmp(ram,before,sizeof ram));
    else {
        unsigned at=16;
        for (unsigned r=0;r<3;r++) {
            if (r!=which) { assert(!memcmp(ram+at,before+16+
                (r>0?sizes[0]:0)+(r>1?sizes[1]:0),sizes[r])); at+=sizes[r]; }
        }
        assert(word(ram+6)==0x8000+at && !word(ram+at));
        assert(!memcmp(ram,before,6));
    }
}
int main(void) {
    const char *path[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_RAW")};
    const char *md5[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_US_BIN};
    unsigned n=0;
    for (unsigned r=0;r<2;r++) if (path[r]) {
        FILE *f=fopen(path[r],"rb"); assert(f && !fseek(f,0,SEEK_END));
        long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
        uint8_t *track=malloc((size_t)len); assert(track && fread(track,1,(size_t)len,f)==(size_t)len);
        fclose(f); TheronV1SceneColdBootstrap boot;
        assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)len,md5[r],&boot));
        for (unsigned game=0;game<2;game++) for (unsigned which=0;which<4;which++)
            run(&boot,r==0,game!=0,which);
        free(track); ++n;
    }
    if (!n) return 77;
    puts("PASS: populated BM_DELETE first/middle/last/missing"); return 0;
}
