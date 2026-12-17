#include "theron_v1_native_cold_stage2.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#include "theron_v1_vdc_device.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)event; (void)line; (void)flags; ++*(unsigned *)ctx; return true; }
static bool scan_fail(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return false; }
static bool read_io(void *ctx,uint32_t addr,uint8_t *v)
{ (void)ctx; if (addr==0x1ff803u) { *v=0; return true; } return false; }
static bool write_io(void *ctx,uint32_t addr,uint8_t v)
{ (void)ctx; (void)addr; (void)v; return false; }
static bool speed(void *ctx,bool high) { (void)ctx; (void)high; return true; }
static bool speed_probe(void *ctx,bool high)
{
    unsigned *count=ctx;
    assert(*count<2 && high==(*count==1));
    ++*count; return true;
}
static void check(const char *path,const char *md5,bool bm_case)
{
    FILE *f=fopen(path,"rb"); assert(f);
    assert(!fseek(f,0,SEEK_END)); long size=ftell(f); assert(size>0);
    rewind(f); uint8_t *track=malloc((size_t)size); assert(track);
    assert(fread(track,1,(size_t)size,f)==(size_t)size); fclose(f);
    TheronV1SceneColdBootstrap boot;
    assert(theron_v1_scene_cold_bootstrap_read(track,(size_t)size,md5,&boot)); free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(ram && cd && vdc);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,read_io,write_io,NULL};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1ColdCpu cpu={0x4002,0x51,0x23,0x45,0xc0,0x01};
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile);
    TheronV1NativeColdStage2 *native=calloc(1,sizeof *native); assert(profile && native);
    profile->assets_verified=1; memcpy(profile->graphics_md5,md5,33);
    profile->scene_cold_bootstrap=boot;
    memcpy(cd+24u*8192u,boot.bytes,sizeof boot.bytes);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0}; assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0; unsigned events=0;
    TheronV1VcePalettePorts vce={0}; theron_v1_vce_palette_init(&vce);
    TheronV1AdpcmSchedule audio={0}; assert(theron_v1_adpcm_schedule_init(&audio,44100));
    cd[24u*8192u+2u]^=1;
    assert(!theron_v1_native_cold_stage2_bind(native,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,&events,THERON_CPU_CLOCK_HIGH,speed,NULL));
    cd[24u*8192u+2u]^=1;
    assert(theron_v1_native_cold_stage2_bind(native,profile,&storage,mpr,&cpu,&display,
        &vce,&control,&audio,0,0,scan,&events,THERON_CPU_CLOCK_HIGH,speed,NULL));
    assert(!memcmp(cd+24u*8192u,boot.bytes,sizeof boot.bytes));
    TheronV1ColdStage2Timed *timed=&native->stage2;
    TheronV1SceneColdHost *host=&native->runtime.host;
    TheronV1HostLineClock *line=&native->runtime.line;
    assert(timed->host==host && timed->audio==&native->runtime.audio && timed->audio->line==line);
    if (bm_case) {
        /* Start at the authenticated caller, using a controlled formatted
         * empty hardware directory. The instruction path sets arguments. */
        host->cpu.pc=0x40e3; host->cpu.sp=0xfd;
        ram[0x1fe]=0x4f; ram[0x1ff]=0x40;
        memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88;
        backup[6]=0x10; backup[7]=0x80;
        ram[0xf3]=0x27; ram[0xf7]=3;
        TheronV1ColdStage2TimedResult r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<32 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe04e);
        TheronV1ColdCpu entry=host->cpu;
        unsigned speeds=0;
        backup[16]=1;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED && !speeds && !timed->bm_active);
        assert(!memcmp(&entry,&host->cpu,sizeof entry));
        backup[16]=0;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT && speeds==2 && timed->bm_active);
        assert(!theron_v1_cold_stage2_timed_resume(timed,&entry));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==
            THERON_STAGE2_TIMED_BLOCKED);
        uint64_t used=0,elapsed=line->master.elapsed_master;
        assert(theron_v1_cold_stage2_timed_bm_read_advance(timed,100,8,&used)==
            THERON_STAGE2_TIMED_READY && used==100 && line->master.elapsed_master==elapsed+100);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x4166 && host->cpu.a==1 && !timed->bm_active && !timed->service_wait);
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_INVALID);
        r=THERON_STAGE2_TIMED_STEP;
        for (unsigned i=0;i<10 && r==THERON_STAGE2_TIMED_STEP;i++)
            r=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
        assert(r==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe054);
        speeds=0;
        assert(theron_v1_cold_stage2_timed_bm_read_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED);
        backup[16]=1;
        assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_UNSUPPORTED && !speeds && host->cpu.pc==0xe054);
        backup[16]=0;
        uint8_t saved_backup[2048]; memcpy(saved_backup,backup,sizeof saved_backup);
        assert(theron_v1_cold_stage2_timed_bm_delete_begin(timed,speed_probe,&speeds)==
            THERON_STAGE2_TIMED_WAIT && speeds==2);
        assert(theron_v1_cold_stage2_timed_bm_read_poll(timed)==THERON_STAGE2_TIMED_INVALID);
        assert(theron_v1_cold_stage2_timed_bm_read_advance(timed,1,1,&used)==
            THERON_STAGE2_TIMED_INVALID && used==0);
        assert(theron_v1_cold_stage2_timed_bm_delete_advance(timed,100,8,&used)==
            THERON_STAGE2_TIMED_READY && used==100);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_WAIT);
        display.status=0x20;
        assert(theron_v1_cold_stage2_timed_bm_delete_poll(timed)==THERON_STAGE2_TIMED_READY);
        assert(host->cpu.pc==0x4175 && host->cpu.a==1 && !timed->service_wait);
        assert(!memcmp(saved_backup,backup,sizeof saved_backup));
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x4176);
        assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
        assert(host->cpu.pc==0x40e6 && (host->cpu.p&1));
        free(native); free(profile); free(vdc); free(cd); free(ram); return;
    }
    TheronV1ColdCpu before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,99,4)==THERON_STAGE2_TIMED_INVALID);
    assert(!memcmp(&before,&host->cpu,sizeof before));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,0)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4009 && line->master.elapsed_master==321 && line->master.phase==321);
    before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_LOW,0)==THERON_STAGE2_TIMED_BLOCKED);
    assert(!memcmp(&before,&host->cpu,sizeof before) && line->master.elapsed_master==321);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_LOW,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4010 && line->master.elapsed_master==321+9420 && events>0);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4011 && line->master.elapsed_master==321+9420+6);
    assert(theron_v1_cold_stage2_timed_drain(timed,0)==THERON_STAGE2_TIMED_READY);
    /* Controlled service boundary with the source-owned nested frames. */
    host->cpu.pc=0xe04e; host->cpu.sp=0xf0;
    const uint8_t frames[]={0x65,0x41,0xe5,0x40,0x4f,0x40};
    memcpy(ram+0x1f1,frames,sizeof frames);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_SERVICE);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_BLOCKED);
    uint64_t service_used=0;
    assert(theron_v1_cold_stage2_timed_service_advance(timed,100,1,&service_used)==THERON_STAGE2_TIMED_READY);
    assert(service_used==100);
    TheronV1ColdCpu returned=host->cpu; returned.pc=0x4166; returned.sp=0xf2;
    returned.sp=0xf3; assert(!theron_v1_cold_stage2_timed_resume(timed,&returned));
    returned.sp=0xf2; assert(theron_v1_cold_stage2_timed_resume(timed,&returned));
    /* The external CD_READ has returned through its actual source frame.
     * Execute the live caller through CD_EXEC, including a rejected return. */
    host->cpu.pc=0xe009; host->cpu.sp=0xfd;
    ram[0x1fe]=0xcf; ram[0x1ff]=0x40;
    ram[0x100]=0x6b; ram[0x101]=0x40;
    /* Use a non-wrapping stack for the nested caller frame. */
    host->cpu.sp=0xf9;
    ram[0x1fa]=0xcf; ram[0x1fb]=0x40; ram[0x1fc]=0x6b; ram[0x1fd]=0x40;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_SERVICE);
    returned=host->cpu; returned.pc=0x40d0; returned.sp=0xfc; returned.a=0;
    assert(!theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    returned.sp=0xfb;
    assert(theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    TheronV1ColdStage2TimedResult cd_result=THERON_STAGE2_TIMED_STEP;
    for (unsigned i=0;i<32 && cd_result==THERON_STAGE2_TIMED_STEP;i++)
        cd_result=theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8);
    assert(cd_result==THERON_STAGE2_TIMED_SERVICE && host->cpu.pc==0xe00f);
    returned=host->cpu; returned.pc=0x40a7; returned.sp=(uint8_t)(host->cpu.sp+2u);
    assert(theron_v1_cold_stage2_timed_cd_resume(timed,&returned));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x4080);
    /* Controlled entry at the source-authenticated $4055 TII. */
    host->cpu.pc=0x4055; host->cpu.a=0x80; host->bus.mpr[3]=0x80;
    before=host->cpu;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,0)==THERON_STAGE2_TIMED_BLOCKED);
    assert(!memcmp(&before,&host->cpu,sizeof before));
    uint64_t elapsed=line->master.elapsed_master;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_STEP);
    assert(host->cpu.pc==0x405c && line->master.elapsed_master==elapsed+1379u*3u);
    /* Drive the shared clock to just before a physical frame wrap. */
    uint64_t target=261u*1365u+1300u, used=0;
    assert(theron_v1_host_audio_clock_advance(&native->runtime.audio,
        target-line->master.elapsed_master,262,&used)==THERON_V1_CLOCK_BRIDGE_ADVANCED);
    host->cpu.pc=0x4002;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,1)==THERON_STAGE2_TIMED_FRAME);
    assert(host->cpu.pc==0x4009 && timed->pending_master==256);
    assert(theron_v1_cold_stage2_timed_next_frame(timed));
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_BLOCKED);
    assert(theron_v1_cold_stage2_timed_drain(timed,0)==THERON_STAGE2_TIMED_READY);
    assert(line->master.elapsed_master==target+321 && !timed->pending_master);
    line->callback=scan_fail;
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_FAILED);
    assert(timed->faulted && timed->pending_master && host->cpu.pc==0x4010);
    assert(theron_v1_cold_stage2_timed_step(timed,THERON_CPU_CLOCK_HIGH,8)==THERON_STAGE2_TIMED_FAILED);
    free(native); free(profile);
    free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0; for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i],false); check(paths[i],ids[i],true); ++n; }
    if (!n) return 77;
    puts("PASS: source-authenticated stage 2 timed prefix"); return 0;
}
