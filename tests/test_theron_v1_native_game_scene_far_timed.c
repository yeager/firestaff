#include "theron_v1_scene_a097.h"
#include "theron_v1_native_game_timed.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *c,TheronV1HostScanEvent e,unsigned line,int f)
{ (void)c; (void)e; (void)line; (void)f; return true; }
static bool irq(void *c,uint8_t p,TheronV1CpuIrqSample *s)
{ (void)c; *s=(TheronV1CpuIrqSample){p,0,0}; return true; }
static void block(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++)
        assert(theron_v1_scene_cold_bus_write(b,(uint16_t)(a+i),p[i]));
}
static void run(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneFarCallSource far;
    TheronV1NativeSceneClipEntrySource clip;
    TheronV1NativeSceneFlagMapSource flag;
    TheronV1SceneA097Source prelude;
    assert(theron_v1_native_scene_far_call_read(track,(size_t)len,md5,&far));
    assert(theron_v1_native_scene_clip_entry_read(track,(size_t)len,md5,&clip));
    assert(theron_v1_native_scene_flag_map_read(track,(size_t)len,md5,&flag));
    assert(theron_v1_scene_a097_read(track,(size_t)len,md5,&prelude));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdHost host={0};
    uint8_t initial[]={0xff,0xf8,0x80,0,0,0,0,0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,initial,false));
    host.bound=true; host.cpu=(TheronV1ColdCpu){.pc=0x4002,.sp=0xf0,.p=4};
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0};
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0;
    TheronV1HostLineClock line;
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    TheronV1AdpcmSchedule audio={0};
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1HostAudioClockBridge bridge;
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    TheronV1ColdStage2Timed timed;
    assert(theron_v1_cold_stage2_timed_bind(&timed,&host,&bridge));
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,&timed,irq,NULL,4));
    /* Enter at the authenticated far-call seam. Earlier scene phases are
     * independently tested by the full timed-game test. */
    game.scene_chain_enabled=true; game.scene_setup_enabled=true; game.scene_flag_map=flag;
    assert(theron_v1_native_game_timed_enable_scene_far(&game,&far,&clip));
    host.bus.mpr[2]=0x68; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
    block(&host.bus,0xa1d1,far.caller,sizeof far.caller);
    block(&host.bus,0xc1df,far.dispatch,sizeof far.dispatch);
    block(&host.bus,far.enter_pc,far.enter,sizeof far.enter);
    block(&host.bus,far.clear_pc,far.clear,sizeof far.clear);
    block(&host.bus,far.resume_pc,far.resume,sizeof far.resume);
    block(&host.bus,0xc200,clip.code,sizeof clip.code);
    static const uint8_t prefix[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
    block(&host.bus,0xc39e,prefix,sizeof prefix);
    block(&host.bus,0x411d,prelude.fill_pair,sizeof prelude.fill_pair);
    ram[0]=0x68; ram[1]=0x76; ram[2]=0x98;
    host.cpu=(TheronV1ColdCpu){.pc=0xa1d1,.sp=0xf0,.p=4};
    game.scene_phase=11;
    uint64_t start=line.master.elapsed_master;
    TheronV1NativeGameTimedResult r=THERON_NATIVE_GAME_TIMED_STEP;
    for (unsigned i=0;i<200 && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        uint16_t vector=0;
        r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL) {
            fprintf(stderr,"result %d pc %04x phase %u step %u\n",r,host.cpu.pc,game.scene_phase,i); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host.cpu.pc==0xc240);
    assert(game.scene_phase==13 && host.cpu.sp==0xea && line.master.elapsed_master>start);
    assert(!theron_v1_native_game_timed_scene_far_resume(&game,host.cpu.p));
    /* Model the external owner's completed RTS contract only. */
    host.cpu.pc=0xc1e5; host.cpu.sp=game.scene_far_return_sp;
    host.cpu.p=6;
    assert(theron_v1_native_game_timed_scene_far_resume(&game,6));
    assert(!theron_v1_native_game_timed_scene_far_resume(&game,6));
    r=THERON_NATIVE_GAME_TIMED_STEP;
    ram[0x72b]=5;
    for (unsigned i=0;i<100 && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        uint16_t vector=0;
        r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL) {
            fprintf(stderr,"result %d pc %04x phase %u step %u\n",r,host.cpu.pc,game.scene_phase,i); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host.cpu.pc==0xa1d8);
    assert(host.cpu.sp==0xf0 && ram[1]==0x76 && ram[2]==0x98);
    free(track); free(ram); free(cd); free(vdc);
    puts("Timed native far call: mapper handoff and resumed inline return");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if (!jp && !us) return 77;
    if (jp) run(jp,"b7afb338ad31be1025b53f9aff12d73a");
    if (us) run(us,"f23601102138f87c33025877767ebf76");
    return 0;
}
