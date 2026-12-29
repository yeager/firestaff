/* Private source-qualified movement timing regression. Input is a verified
 * pre-TII capture, never a constructed dungeon or a runtime save format. */
#include "theron_v1_native_game_timed.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int frame)
{ (void)ctx; (void)event; (void)line; (void)frame; return true; }
static bool irq(void *ctx,uint8_t p,TheronV1CpuIrqSample *sample)
{ (void)ctx; *sample=(TheronV1CpuIrqSample){p,0,0}; return true; }
static unsigned char *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    unsigned char *b=malloc((size_t)n); assert(b && fread(b,1,(size_t)n,f)==(size_t)n);
    fclose(f); *size=(size_t)n; return b;
}
static void run(const unsigned char *record,const unsigned char *track,size_t n,
                bool gate)
{
    uint8_t ram[8192],cd[262144]={0},backup[2048]={0};
    memcpy(ram,record+15,sizeof ram);
    TheronV1NativeGameDirectionSource source={0};
    assert(theron_v1_native_game_direction_source(track,n,
        "62a39bbf43415c9739c41c2481080a49",&source));
    /* Only $6E code is consumed before the next scene handoff. */
    const size_t bank=0x81800u+6u*8192u-224u*2048u;
    assert(bank<=n && 8192u<=n-bank);
    memcpy(cd+6u*8192u,track+bank,8192);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup};
    TheronV1SceneColdHost host={0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,record+7,false));
    host.bound=true;
    host.cpu=(TheronV1ColdCpu){.pc=gate?0xc218u:0xc1fcu,.a=record[2],
        .x=record[3],.y=record[4],.p=record[5],.sp=record[6]};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock display={0};
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    uint8_t control=0;
    TheronV1HostLineClock line;
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    TheronV1AdpcmSchedule adpcm={0}; assert(theron_v1_adpcm_schedule_init(&adpcm,44100));
    TheronV1HostAudioClockBridge bridge;
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&adpcm));
    TheronV1ColdStage2Timed timed;
    /* Bind the clock owner at its required entry, then install the
     * authenticated capture's CPU and mapping for this isolated test. */
    TheronV1ColdCpu captured=host.cpu;
    host.cpu.pc=0x4002u; host.cpu.p=4u; host.bus.mpr[2]=0x80u;
    assert(theron_v1_cold_stage2_timed_bind(&timed,&host,&bridge));
    host.cpu=captured; host.bus.mpr[2]=record[9];
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,&timed,irq,NULL,host.cpu.p));
    /* The test enters an already-qualified main-loop owner, as in the
     * independent native command tests. No input or map state is fabricated. */
    game.direction_source=source; game.direction_enabled=true;
    unsigned steps=0; bool copied=false, saw_classify=false;
    uint64_t commit_start=line.master.elapsed_master;
    while (host.cpu.pc!=0xc22eu && host.cpu.pc!=0xc23fu && steps++<100u) {
        uint16_t pc=host.cpu.pc,vector=0;
        if (pc==0xc218u) saw_classify=true;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(&timed));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"timed movement stopped at %04x result %d\n",pc,r);
            abort();
        }
        if (pc==0xc1fcu && host.cpu.pc==0xc203u) {
            copied=true;
            assert(line.master.elapsed_master-commit_start==29u*3u);
            uint8_t expected[8192]; memcpy(expected,record+15,sizeof expected);
            uint8_t sp=record[6];
            expected[0x100u+sp]=record[4];
            expected[0x100u+(uint8_t)(sp-1u)]=record[2];
            expected[0x100u+(uint8_t)(sp-2u)]=record[3];
            expected[0x40]=record[15+0xb4]; expected[0x41]=record[15+0xb5];
            assert(!memcmp(ram,expected,sizeof expected));
        }
    }
    assert(steps<100u);
    assert(gate ? saw_classify : copied);
    if (!gate) assert(!memcmp(ram+0x40,record+15+0xb4,2));
    else assert(!memcmp(ram+0x40,record+15+0x40,2));
    if (gate) assert(ram[0xb3]==(record[15+0xad]==4u?1u:3u));
    free(vdc);
}
int main(int argc,char **argv)
{
    if (argc!=3) return 2;
    size_t n; unsigned char *track=load(argv[1],&n);
    FILE *f=fopen(argv[2],"rb"); assert(f);
    uint8_t record[8207]; assert(fread(record,1,sizeof record,f)==sizeof record &&
        fgetc(f)==EOF); fclose(f);
    assert(record[0]==0xfc && record[1]==0xc1 && record[8]==0xf8 && record[13]==0x6e);
    run(record,track,n,false);
    /* The C218 entry is a separate instruction-level branch test using the
     * same captured RAM, not an observed entry at this PC. */
    run(record,track,n,true);
    free(track); puts("PASS: timed captured position commit and C218 classification");
    return 0;
}
