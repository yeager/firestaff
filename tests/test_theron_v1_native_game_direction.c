#include "theron_v1_startup_5be4.h"
#include "theron_v1_native_game_direction.h"
#include "theron_v1_native_game_command.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_game_irq_return.h"
#include "theron_v1_scene_direction_zero.h"
#include "theron_v1_scene_direction_display.h"
#include "theron_v1_scene_direction_sub312.h"
#include "theron_v1_scene_cold_bank87.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool test_vdc_read(void *ctx,uint32_t physical,uint8_t *value)
{
    if ((physical&0x1ffffcu)!=0x1fe000u) return false;
    return theron_v1_vdc_device_read_vrr(ctx,(uint8_t)(physical&3u),value);
}

static bool test_vdc_write(void *ctx,uint32_t physical,uint8_t value)
{
    if ((physical&0x1ffffcu)!=0x1fe000u) return false;
    (void)theron_v1_vdc_device_write(ctx,(uint8_t)(physical&3u),value,NULL);
    return true;
}

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }

static bool command_sample(void *context,uint8_t p,TheronV1CpuIrqSample *out)
{
    (void)context; *out=(TheronV1CpuIrqSample){p,0,0}; return true;
}

/* Independent projection of $D328 through the first dispatch. The caller
 * supplies controlled RAM; all executed instructions come from the original track. */
typedef struct {
    uint16_t pc;
    uint8_t phase,last,aux,save_mode,save_aux,input;
} PostExpected;
static PostExpected post_expected(uint8_t input,uint8_t phase,uint8_t last,
    uint8_t aux,uint8_t mode,uint8_t saved_aux,uint8_t ca,uint8_t c9)
{
    PostExpected e={0xd3bc,phase,last,aux,0, saved_aux,input};
    if (input&15u) return e;
    uint8_t dirs=input&0xf0u;
    if (dirs==last && ++e.phase<12u) return e;
    e.phase=0; e.last=dirs; e.save_mode=mode; e.save_aux=aux;
    if ((input&0x40u) || (input&0x10u)) {
        uint8_t v=(input&0x40u)?ca:c9;
        e.pc=v==0xffu?0xd3bc:v?0xd3ab:0xd41a;
    } else if (input&0x80u) { --e.aux; e.pc=0xd388; }
    else if (input&0x20u) { ++e.aux; e.pc=0xd388; }
    return e;
}

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    assert(theron_v1_native_game_command_source(track,(size_t)len,md5));
    assert(!theron_v1_native_game_command_source(track,(size_t)len,"invalid"));
    TheronV1NativeGameDirectionSource source={0};
    TheronV1SceneDirectionZeroSource reference={0};
    TheronV1SceneDirectionDisplaySource display_source={0};
    TheronV1SceneDirectionSub312Source subsource={0};
    TheronV1SceneColdBanks68To6B *banks=malloc(sizeof *banks); assert(banks);
    assert(theron_v1_native_game_direction_source(track,(size_t)len,md5,&source));
    TheronV1NativeGameIrqReturnSource irq_source={0};
    assert(theron_v1_native_game_irq_return_source(track,(size_t)len,md5,&irq_source));
    assert(!theron_v1_native_game_direction_source(track,(size_t)len,"invalid",&source));
    assert(theron_v1_scene_direction_zero_read(track,(size_t)len,md5,&reference));
    assert(theron_v1_scene_direction_display_read(track,(size_t)len,md5,&display_source));
    assert(theron_v1_scene_direction_sub312_read(track,(size_t)len,md5,&subsource));
    assert(theron_v1_scene_cold_banks68_6b_read(track,(size_t)len,md5,banks));
    TheronV1SceneColdBanks6CTo6F *more=malloc(sizeof *more); assert(more);
    assert(theron_v1_scene_cold_banks6c_6f_read(track,(size_t)len,md5,more));
    /* Retain the original bank used by the pose draw's MPR5 mapper.
     * Raw Track02 includes its region's pregap and sector headers. */
    uint8_t pose_bank[8192];
    bool raw=strcmp(md5,THERON_TRACK02_MD5_JP_BIN)==0 ||
             strcmp(md5,THERON_TRACK02_MD5_US_BIN)==0;
    for(unsigned sector=0;sector<4;sector++) {
        size_t user=0x21800u+sector*2048u;
        size_t off=raw?((source.jp?224u:225u)+user/2048u)*2352u+16u:user;
        assert(off+2048u<=(size_t)len);
        memcpy(pose_bank+sector*2048u,track+off,2048u);
    }
    /* The bitmap builder maps bank $74 before its second table read.
     * Retain its original user sectors rather than zero-filled CD RAM. */
    uint8_t product_bank[8192];
    for(unsigned sector=0;sector<4;sector++) {
        size_t user=0x29800u+sector*2048u;
        size_t off=raw?((source.jp?224u:225u)+user/2048u)*2352u+16u:user;
        assert(off+2048u<=(size_t)len);
        memcpy(product_bank+sector*2048u,track+off,2048u);
    }
    uint8_t glyph_bank[8192];
    for(unsigned sector=0;sector<4;sector++) {
        size_t user=0x23800u+sector*2048u;
        size_t off=raw?((source.jp?224u:225u)+user/2048u)*2352u+16u:user;
        assert(off+2048u<=(size_t)len);
        memcpy(glyph_bank+sector*2048u,track+off,2048u);
    }
    free(track);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    memcpy(cd,banks->bytes,sizeof banks->bytes); free(banks);
    memcpy(cd+4u*8192u,more->bytes,sizeof more->bytes); free(more);
    memcpy(cd+8u*8192u,pose_bank,sizeof pose_bank);
    memcpy(cd+9u*8192u,glyph_bank,sizeof glyph_bank);
    memcpy(cd+12u*8192u,product_bank,sizeof product_bank);
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,NULL,0,NULL,NULL,NULL};
    storage.read_other=test_vdc_read;
    storage.write_other=test_vdc_write;
    storage.other_context=vdc;
    uint8_t mpr[]={0xff,0xf8,0x68,0x81,0x82,0x83,0x6b,0};
    TheronV1SceneColdHost host={0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false)); host.bound=true;
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge bridge={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
    /* Exercise the timed coordinator's real JSR handoff against the
     * authenticated regional bank. CPU and stack are controlled test inputs.
     * The JSR itself pushes the live return word before direction begins. */
    {
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge};
        TheronV1NativeGameTimed game={
            .timed=&timed,.bound=true,.joy_active=true,.pad_speed=THERON_CPU_CLOCK_HIGH,
            .joy_source={true,source.jp},.direction_source=source,.direction_enabled=true
        };
        uint16_t jsr=source.jp?0x471du:0x4723u;
        uint16_t entry=source.jp?0xd26bu:0xd279u;
        memset(ram,0,8192);
        host.cpu=(TheronV1ColdCpu){jsr,0x51,0x22,0x35,0x04,0xf0};
        uint64_t before=line.master.elapsed_master;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.direction.active && !game.joy_active && host.cpu.pc==entry &&
            host.cpu.sp==0xee && !vector && line.master.elapsed_master==before+21u);
        assert(ram[0x1ef]==(source.jp?0x1f:0x25) && ram[0x1f0]==0x47);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==entry+2u && host.cpu.a==0 &&
            line.master.elapsed_master==before+27u);
    }
    /* The original teleporter trace records $C2AF copying $02/$03 to
     * $40/$41 at frame 4238. Registers and caller stack here are controlled;
     * this checks the actual timed dispatcher, not live reachability. */
    {
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={
            .timed=&timed,.bound=true,.sample=command_sample,
            .direction_source=source,.direction_enabled=true
        };
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        memset(ram,0,8192);
        ram[0xb4]=2; ram[0xb5]=3;
        host.cpu=(TheronV1ColdCpu){0xc2af,0x51,0x22,0x35,0x04,0xeb};
        assert(theron_v1_native_game_command_owns(&host.bus,0xc2af));
        uint64_t before=line.master.elapsed_master;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!vector && host.cpu.pc==0xc2b6 && host.cpu.sp==0xeb &&
            host.cpu.a==0x51 && host.cpu.x==0x22 && host.cpu.y==0x35 &&
            host.cpu.p==0x04 && ram[0x40]==2 && ram[0x41]==3 &&
            line.master.elapsed_master==before+87u);
        assert(theron_v1_native_game_command_owns(&host.bus,0xc2b6));
        /* Reject a changed instruction before writing the pose. */
        game.faulted=false;
        host.cpu=(TheronV1ColdCpu){0xc2af,0x51,0x22,0x35,0x04,0xeb};
        ram[0x40]=ram[0x41]=0;
        size_t off=(0x6eu-0x68u)*8192u+0x2afu;
        cd[off]^=1u;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_FAILED);
        assert(host.cpu.pc==0xc2af && !ram[0x40] && !ram[0x41]);
        cd[off]^=1u;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x69));
        assert(!theron_v1_native_game_command_owns(&host.bus,0xc2af));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
    }
    /* Compose the original $C2AF copy with its mapper and both status
     * branches. The trace supplies the copied $02/$03; other state is
     * controlled to exercise both paths without claiming live reachability. */
    for (unsigned status=0;status<2;status++) {
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={
            .timed=&timed,.bound=true,.sample=command_sample,
            .direction_source=source,.direction_enabled=true
        };
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        memset(ram,0,8192);
        ram[0]=0x68; ram[0xae]=0x0c; ram[0xa5]=(uint8_t)status;
        ram[0xb4]=2; ram[0xb5]=3;
        host.cpu=(TheronV1ColdCpu){0xc2af,0x51,0x22,0x35,0x04,0xeb};
        uint16_t mapper=source.jp?0x44e7u:0x44edu,vector=0;
        const uint16_t pcs[]={0xc2af,0xc2b6,0xc2b8,mapper,
            (uint16_t)(mapper+1u),(uint16_t)(mapper+2u),(uint16_t)(mapper+3u),
            (uint16_t)(mapper+5u),(uint16_t)(mapper+7u),(uint16_t)(mapper+8u),
            (uint16_t)(mapper+9u),0xc2bb,0xc2bd};
        const unsigned clocks[]={29,4,7,3,3,2,4,5,4,4,7,4,status?2u:4u};
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
            assert(host.cpu.pc==pcs[i]);
            uint64_t before=line.master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(!vector && line.master.elapsed_master==before+3u*clocks[i]);
            if (i==2) {
                assert(host.cpu.sp==0xe9 && ram[0x1ea]==0xba && ram[0x1eb]==0xc2);
            }
        }
        assert(host.bus.mpr[3]==0x74 && host.cpu.sp==0xeb &&
            ram[0x40]==2 && ram[0x41]==3);
        if (status) {
            assert(host.cpu.pc==0xc2bf);
            for (unsigned i=0;i<2;i++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                    &vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host.cpu.pc==0xc70c && host.cpu.sp==0xe9 &&
                ram[0x1ea]==0xc3 && ram[0x1eb]==0xc2);
        } else {
            assert(host.cpu.pc==0xc2c4);
            ram[0xa9]=0xff;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(host.cpu.pc==0xc2c6 && ram[0xa9]==0);
        }
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x81));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
    }
    /* Exercise the two source extractors with controlled packed records.
     * The status-call path stops at the actual $5D62/$5D64 JSR. */
    for (unsigned absolute=0;absolute<2;absolute++) {
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={
            .timed=&timed,.bound=true,.sample=command_sample,
            .direction_source=source,.direction_enabled=true
        };
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        memset(ram,0,8192);
        ram[0x3a]=0; ram[0x3b]=0x22; ram[0x203]=absolute?0x18:0x08;
        ram[0x3f]=1; ram[0x8a]=0xff;
        host.cpu=(TheronV1ColdCpu){0xc2c4,0x51,0x22,0x35,0x04,0xeb};
        uint16_t first=source.jp?0x53a9u:0x53abu;
        uint16_t second=source.jp?0x53b0u:0x53b2u,vector=0;
        const uint16_t pcs[]={0xc2c4,0xc2c6,first,(uint16_t)(first+2),
            (uint16_t)(first+4),(uint16_t)(first+6),0xc2c9,0xc2ca,
            second,(uint16_t)(second+2),(uint16_t)(second+4),
            (uint16_t)(second+5),(uint16_t)(second+6),(uint16_t)(second+8),
            0xc2cd,0xc2ce};
        const unsigned clocks[]={4,7,2,7,2,7,3,7,2,7,2,2,2,7,4,absolute?4u:2u};
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
            assert(host.cpu.pc==pcs[i]);
            uint64_t before=line.master.elapsed_master;
            int result=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
            if(result!=THERON_NATIVE_GAME_TIMED_STEP) fprintf(stderr,"i=%u pc=%x sp=%x result=%d\n",i,host.cpu.pc,host.cpu.sp,result);
            assert(result==THERON_NATIVE_GAME_TIMED_STEP);
            assert(!vector && line.master.elapsed_master==before+3u*clocks[i]);
        }
        assert(!ram[0xa9] && host.cpu.sp==0xeb);
        if (!absolute) {
            assert(host.cpu.pc==0xc2d0);
            for (unsigned i=0;i<3;i++)
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                    &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        }
        assert(host.cpu.pc==0xc2d5 && host.cpu.a==(absolute?2u:3u));
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==(source.jp?0x45ddu:0x45e3u) && host.cpu.sp==0xe9 &&
            ram[0x1ea]==0xd7 && ram[0x1eb]==0xc2 &&
            line.master.elapsed_master==before+21u);
        /* The far wrapper is a separate owner. Exercise the source's
         * post-return branch with an explicitly controlled return state. */
        memset(&game.pose_far,0,sizeof game.pose_far); /* Controlled post-return fixture. */
        host.cpu.pc=0xc2da; host.cpu.sp=0xeb;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xc328);
        /* Exercise both authentic post-pose dispatch branches. */
        for (unsigned a6=0;a6<2;a6++) {
            ram[0xa6]=(uint8_t)a6;
            host.cpu.pc=0xc328;
            const unsigned cc[]={4,a6?2u:4u,4};
            for (unsigned j=0;j<3;j++) {
                uint64_t start=line.master.elapsed_master;
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                    10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(line.master.elapsed_master==start+3u*cc[j]);
            }
            assert(host.cpu.pc==(a6?0xc446u:0xc435u));
        }
        /* Count adjustment can wrap the low byte, borrow from the
         * high byte, and select either the draw or next command path. */
        for (unsigned sample=0;sample<4;sample++) {
            const uint8_t low[]={0,1,2,0}, high[]={0,0,1,1};
            ram[0xb8]=low[sample]; ram[0xb9]=high[sample];
            host.cpu.pc=0xc435;
            const unsigned steps=low[sample]?6u:7u;
            for (unsigned j=0;j<steps;j++) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                    10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
            }
            assert(host.cpu.pc==(sample==1?0xc446u:0xc443u));
            if (sample!=1) {
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,
                    10000,&vector)==THERON_NATIVE_GAME_TIMED_STEP);
                assert(host.cpu.pc==0xc23bu);
            }
            assert(ram[0xb8]==(uint8_t)(low[sample]-1u));
            assert(ram[0xb9]==(uint8_t)(high[sample]-(low[sample]==0u)));
        }
        host.cpu=(TheronV1ColdCpu){0xc2c1,0x11,0,0,0x04,0xeb};
        const uint16_t ground_pcs[]={0xc2c1,0xc70c,0xc70e,0xc710,0xc712};
        const unsigned ground_clocks[]={7,4,4,4,7};
        for (unsigned i=0;i<sizeof ground_pcs/sizeof ground_pcs[0];i++) {
            assert(host.cpu.pc==ground_pcs[i]);
            uint64_t before=line.master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
            assert(!vector && line.master.elapsed_master==before+3u*ground_clocks[i]);
        }
        assert(host.cpu.pc==(source.jp?0x5d62u:0x5d64u) &&
            host.cpu.sp==0xe7 && host.cpu.x==ram[0x40] && host.cpu.y==ram[0x41] &&
            !ram[0x8a] && ram[0x1e8]==0x14 && ram[0x1e9]==0xc7 &&
            ram[0x1ea]==0xc3 && ram[0x1eb]==0xc2);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==(source.jp?0x45ddu:0x45e3u) && host.cpu.sp==0xe5 &&
            ram[0x1e6]==(source.jp?0x64:0x66) && ram[0x1e7]==0x5d);
        /* Return stack after the separate far wrapper has restored MPR6. */
        memset(&game.pose_far,0,sizeof game.pose_far); /* Controlled post-return fixture. */
        host.cpu.pc=source.jp?0x5d67:0x5d69; host.cpu.sp=0xe7;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xc715 && host.cpu.sp==0xe9);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xc2c4 && host.cpu.sp==0xeb);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
    }
    unsigned delta=source.jp?0u:14u, shadow=source.jp?0u:1u;
    unsigned display_done=0, sub_direct=0, sub_nested=0, sub_return=0, sub_reset=0;
    unsigned sub_call=0, table=0, helper=0, dispatch[4]={0}, nested_check=0;
    unsigned post_action=0, post_empty=0, post_restore=0, post_cases=0;
    unsigned action_return=0, action_retry=0, action_success=0;
    unsigned table_entries=0, table_records=0, table_empty=0, table_headers=0;
    unsigned table_zero=0, table_negative=0, root_returns=0;
    unsigned collision_mode=0, collision_direct=0, collision_lookup=0, collision_return=0, search_recheck=0, search_exit=0, search_tail=0, search_borrow_exit=0;
    static const uint8_t xs[]={0x00,0x2d,0x2e,0xb5,0xb6,0xe1,0xe2,0xff};
    static const uint8_t ys[]={0x00,0xdc,0xde,0xff};
    for (unsigned dir=0;dir<16;dir++) for (unsigned phase=0;phase<4;phase++)
    for (unsigned pos=0;pos<32;pos++) {
        memset(ram,0,8192);
        ram[0x1f1]=source.jp?0x1f:0x25; ram[0x1f2]=0x47;
        ram[0]=0x68; ram[0x8b8]=(uint8_t)(dir<<4);
        ram[0x920]=(uint8_t)(phase*8); ram[0x921]=(uint8_t)(phase+4);
        ram[0x91e]=0x9d; ram[0x91f]=0x68;
        ram[0xe7a+shadow]=0x73; ram[0xe3a+shadow]=0x85; ram[0xeba+shadow]=1;
        ram[0x912]=0x53; ram[0x927]=0x46;
        TheronV1SceneDirectionZeroState expected={
            .input_28b8=ram[0x8b8],.phase_2920=ram[0x920],.step_2921=ram[0x921],
            .tmp_291e=ram[0x91e],.tmp_291f=ram[0x91f],.x_2e7a=ram[0xe7a+shadow],
            .y_2e3a=ram[0xe3a+shadow],.flags_2eba=ram[0xeba+shadow],.last_dirs_2912=ram[0x912]};
        TheronV1SceneDirectionZeroRoute route=theron_v1_scene_direction_zero_begin(
            &reference,&expected,false);
        assert(route!=THERON_DIRECTION_ZERO_INVALID);
        host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0x51,0x22,0x35,0x04,0xf0};
        host.bus.mpr[3]=0x81;
        uint64_t before=line.master.elapsed_master;
        TheronV1NativeGameDirection owner={0};
        assert(theron_v1_native_game_direction_begin(&owner,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeGameDirectionResult r=THERON_GAME_DIRECTION_STEP;
        TheronV1SceneDirectionDisplayRoute display_route=THERON_DIRECTION_DISPLAY_INVALID;
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&sprites};
        TheronV1SceneDirectionZeroContinuation parent={.irq=&irq,.stage=1};
        TheronV1SceneDirectionDisplayContinuation call={0};
        bool entered=false, pending=false, reset_applied=false;
        TheronV1SceneDirectionSub312State substate={0};
        TheronV1SceneDirectionSub312Continuation subcall={0};
        TheronV1SceneDirectionSub312Route subroute=THERON_SUB312_INVALID;
        unsigned invocations=0;
        bool called=false, observed=false, stopped_reset=false, stopped_done=false;
        PostExpected post={0};
        bool collision_expected=false, collision_started=false, search_started=false, search_finished=false;
        bool post_started=false, post_called=false, action_entered=false, retry=false;
        bool table_active=false, table_return=false;
        uint16_t table_raw=0, table_ptr=0;
        uint8_t table_header=0, table_first=0, table_next=0, table_flags=0;
        uint8_t post_value=0, post_saved[2]={0};
        uint8_t collision_ce=0, search_saved=0;
        uint8_t collision_mode_expected=0,collision_y_expected=0;
        uint8_t reset_x=0,reset_y=0,reset_flags=0;
        uint64_t done_start=0;
        uint8_t expected_x=0,expected_y=0,expected_c8=0,expected_carry=0,expected_mode=0;
        for (unsigned steps=0;r==THERON_GAME_DIRECTION_STEP;steps++) {
            assert(steps<1000);
            if (host.cpu.pc==(uint16_t)(0xd2f8u+delta)) {
                assert(host.cpu.sp==0xf0);
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                uint64_t ticks=line.master.elapsed_master;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                assert(host.cpu.pc==(uint16_t)(0xd2f8u+delta) && line.master.elapsed_master==ticks);
                unsigned caller=(((source.jp?0x4720u:0x4726u)&8191u));
                cd[caller+1u]^=1u;
                bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                cd[caller+1u]^=1u;
                assert(host.cpu.pc==(uint16_t)(0xd2f8u+delta) && line.master.elapsed_master==ticks);
                ++root_returns;
            }
            if (host.cpu.pc==(uint16_t)(0xd515u+delta) && !table_active) {
                /* The same source table is read from the authenticated mapped
                 * bank. Vary only the test CPU selector and record index. */
                unsigned selected=1u+(table_entries++%12u);
                host.cpu.a=(uint8_t)selected;
                ram[0x90e]=(uint8_t)((table_entries/12u)%3u);
                uint8_t lo,hi;
                assert(theron_v1_scene_cold_bus_read(&host.bus,
                    (uint16_t)((source.jp?0x77ceu:0x77dcu)+2u*selected),&lo));
                assert(theron_v1_scene_cold_bus_read(&host.bus,
                    (uint16_t)((source.jp?0x77cfu:0x77ddu)+2u*selected),&hi));
                table_ptr=(uint16_t)(lo|((uint16_t)hi<<8));
                assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(table_ptr+1u),&table_first));
                assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(table_ptr+2u),&table_header));
                assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(table_ptr+3u),&table_next));
                assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(table_ptr+4u),&table_flags));
                table_raw=(uint16_t)(ram[0x100u|((host.cpu.sp+1u)&255u)]|
                    ((uint16_t)ram[0x100u|((host.cpu.sp+2u)&255u)]<<8));
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                unsigned code=3u*8192u+((0xd515u+delta)&8191u);
                uint64_t ticks=line.master.elapsed_master;
                cd[code]^=1u;
                bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                cd[code]^=1u;
                assert(host.cpu.pc==(uint16_t)(0xd515u+delta) && line.master.elapsed_master==ticks);
                table_active=true; ++table;
            }
            if (table_active && host.cpu.pc==(uint16_t)(0xd536u+delta)) {
                assert((uint16_t)(ram[0xc5]|((uint16_t)ram[0xc6]<<8))==table_ptr);
                assert(ram[0xc7]==table_first && ram[0xc8]==(table_header==0xfeu?2u:table_header));
                ++table_headers;
            }
            if (table_active && host.cpu.pc==(uint16_t)(0xd546u+delta))
                assert(ram[0xc9]==table_next && ram[0xca]==table_flags);
            if (table_active && (host.cpu.pc==(uint16_t)(0xd580u+delta) ||
                                 host.cpu.pc==(uint16_t)(0xd587u+delta))) {
                if (host.cpu.pc==(uint16_t)(0xd580u+delta)) {
                    assert(host.cpu.a==1); ++table_records;
                } else {
                    assert(host.cpu.a==0 || (host.cpu.a&0x80u)); ++table_empty;
                    if (host.cpu.a==0) ++table_zero; else ++table_negative;
                }
                table_return=true;
            }
            if (table_return && host.cpu.pc==(uint16_t)(table_raw+1u)) {
                search_finished=true; break;
            }
            if (host.cpu.pc==(uint16_t)(0xd5c1u+delta)) {
                assert(!entered && route==THERON_DIRECTION_ZERO_CALL_D5C1);
                entered=true;
                assert(host.bus.mpr[3]==0x6b && host.bus.mpr[6]==0x6b);
        if (!called) assert(ram[0x911]==expected.last_2911);
                assert(ram[0x912]==expected.last_dirs_2912 && ram[0x920]==expected.phase_2920);
                assert(ram[0x921]==expected.step_2921 && ram[0x91e]==expected.tmp_291e);
                assert(ram[0x91f]==expected.tmp_291f && ram[0xe7a+shadow]==expected.x_2e7a);
                assert(ram[0xe3a+shadow]==expected.y_2e3a && ram[0xeba+shadow]==expected.flags_2eba);
                /* Controlled CPU test coordinates exercise the display boundaries.
                 * The code and lookup tables always come from the original media. */
                ram[0xe7a+shadow]=xs[pos%8];
                ram[0xe3a+shadow]=ys[pos/8];
                ram[0xeba+shadow]=(uint8_t)(phase&1u);
                pad.input_28b8=ram[0x8b8]; pad.mode_290d=ram[0x90d];
                sprites.x_low[0]=ram[0xe7a+shadow];
                sprites.y_low[0]=ram[0xe3a+shadow];
                sprites.flags[0]=ram[0xeba+shadow];
                display_route=theron_v1_scene_direction_display_begin(
                    &display_source,&irq,&expected,&parent,&call);
                assert(display_route!=THERON_DIRECTION_DISPLAY_INVALID);
            }
            if (host.cpu.pc==(uint16_t)(0xd312u+delta)) {
                assert(!pending);
                /* Test-only values for each source branch, with original code and tables. */
                unsigned which=invocations++ ? 1u : (dir+phase+pos)%4u;
                ram[0xe02+shadow]=(uint8_t)(which==1u);
                ram[0xe04+shadow]=(uint8_t)(which==2u);
                ram[0x925]=0;
                ram[0xdfa+shadow]=(uint8_t)(which==3u);
                if (which==0u) {
                    static const uint8_t modes[]={0,1,13,13};
                    ram[0x90d]=modes[pos%4u];
                    ram[0xdb]=(uint8_t)(pos%4u==2u);
                }
                pad.mode_290d=ram[0x90d]; pad.byte_2920=ram[0x920];
                sprites.x_low[0]=ram[0xe7a+shadow];
                sprites.y_low[0]=ram[0xe3a+shadow];
                sprites.flags[0]=ram[0xeba+shadow];
                substate=(TheronV1SceneDirectionSub312State){
                    .queue_a_2e02=ram[0xe02+shadow],.queue_b_2e04=ram[0xe04+shadow],
                    .count_2925=ram[0x925],.flag_2dfa=ram[0xdfa+shadow]};
                subcall=(TheronV1SceneDirectionSub312Continuation){0};
                subroute=theron_v1_scene_direction_sub312_begin(&subsource,&irq,&substate,&subcall);
                assert(subroute==THERON_SUB312_RETURN || subroute==THERON_SUB312_CALL_D4EC);
                if (which==3u) { ++sub_reset; reset_applied=true; }
                pending=true;
            }
            if (pending && host.cpu.pc==(uint16_t)(0xd2ffu+delta)) {
                assert(subroute==THERON_SUB312_RETURN);
                assert(ram[0x90d]==pad.mode_290d && ram[0x920]==pad.byte_2920);
                assert(ram[0xe7a+shadow]==sprites.x_low[0] &&
                    ram[0xe3a+shadow]==sprites.y_low[0] && ram[0xeba+shadow]==sprites.flags[0]);
                pending=false; ++sub_return;
            }
            if (host.cpu.pc==(uint16_t)(0xd4ecu+delta) && !called) {
                assert(pending && subroute==THERON_SUB312_CALL_D4EC && !called);
                called=true; ++sub_call;
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                expected_mode=ram[0x90d];
                bool table_route=expected_mode && (expected_mode<13u || ram[0xdb]);
                if (!table_route) {
                    expected_mode=0;
                    /* Independent source projection of $D588/$D596. Read its
                     * comparison and value tables from the mapped original bank. */
                    expected_x=12; expected_y=host.cpu.y;
                    uint8_t x=ram[0xe7a+shadow],v=0;
                    expected_carry=(uint8_t)(x==0xff);
                    if (x!=0xff) {
                        unsigned iterations=0;
                        for (;;) {
                            assert(iterations++<128);
                            assert(theron_v1_scene_cold_bus_read(&host.bus,
                                (uint16_t)(0xd5a8u+delta+expected_x),&v));
                            if (x<v) break;
                            expected_x=(uint8_t)(expected_x-2u);
                        }
                    }
                    if (x==0xff) expected_c8=0xff;
                    else {
                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                            (uint16_t)(0xd5a7u+delta+expected_x),&v));
                        if (v&0x80u) {
                            expected_c8=(uint8_t)(v&0x7fu);
                            expected_y=ram[0xe1c+shadow];
                            if (!expected_y) expected_c8=6;
                        } else expected_c8=v;
                    }
                }
            }
            if (host.cpu.pc==(uint16_t)(0xd4ecu+delta) && called) {
                ++nested_check;
                /* The nested call must retain both its own return and the
                 * suspended $D312 caller frame. */
                uint8_t rawlo=ram[0x100u|((host.cpu.sp+1u)&255u)];
                uint8_t rawhi=ram[0x100u|((host.cpu.sp+2u)&255u)];
                unsigned extra=((uint16_t)(rawlo|((uint16_t)rawhi<<8))==
                    (uint16_t)(0xd4bbu+delta))?1u:0u;
                uint16_t raw=(uint16_t)(rawlo|((uint16_t)rawhi<<8));
                if (raw==(uint16_t)(0xd48du+delta) || raw==(uint16_t)(0xd4a2u+delta) ||
                    raw==(uint16_t)(0xd4bbu+delta) || raw==(uint16_t)(0xd3beu+delta) ||
                    raw==(uint16_t)(0xd396u+delta)) {
                    unsigned slot=0x100u|((host.cpu.sp+3u+extra)&255u);
                    ram[slot]^=1u;
                    TheronV1NativeGameDirection bad=owner;
                    assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                    ram[slot]^=1u;
                }
            }
            if (host.cpu.pc==(uint16_t)(0xd588u+delta)) {
                ++helper;
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
            }
            if (host.cpu.pc==(uint16_t)(0xd328u+delta)) {
                pending=false;
                assert(called && host.cpu.a==0x50 && host.cpu.x==expected_x &&
                    host.cpu.y==expected_y && (host.cpu.p&1u)==expected_carry);
                assert(ram[0x90d]==expected_mode && ram[0xc8]==expected_c8 &&
                    ram[0xc7]==0xff && ram[0xc9]==2 && ram[0xca]==0xff && ram[0x911]==0x50);
                /* Exercise the independent direction branches after the
                 * helper returns. These values are test inputs, not game data. */
                static const uint8_t inputs[]={1,0x80,0x20,0x40,0x40,0x40,0x10,0x10,0x10,0};
                static const uint8_t values[]={0xff,0xff,0xff,0xff,5,0,0xff,5,0,0xff};
                unsigned k=(dir+phase+pos)%10u;
                ram[0x8b8]=inputs[k]; ram[0x912]=(uint8_t)((pos&1u)?inputs[k]&0xf0u:0xffu);
                ram[0x920]=(uint8_t)((pos&2u)?11u:0u);
                ram[0x90e]=(uint8_t)(pos*7u);
                ram[0x90f]=0; ram[0x910]=0xa5;
                ram[0xca]=ram[0xc9]=values[k];
                if (k==5u || k==8u) ram[0xdb]=1;
                if (k==1u || k==2u) {
                    static const uint8_t modes[]={0,1,13,13};
                    ram[0x90d]=modes[pos%4u]; ram[0xdb]=(uint8_t)(pos&1u);
                }
                post=post_expected(ram[0x8b8],ram[0x920],ram[0x912],ram[0x90e],
                    ram[0x90d],ram[0x910],ram[0xca],ram[0xc9]);
                /* No TII executes on the two early exits. */
                if ((inputs[k]&15u) || ((inputs[k]&0xf0u)==ram[0x912] &&
                    (uint8_t)(ram[0x920]+1u)<12u)) post.save_mode=ram[0x90f];
            }
            if (called && !pending && !observed &&
                host.cpu.pc==(uint16_t)(post.pc+delta)) {
                observed=true;
                assert(ram[0x920]==post.phase && ram[0x912]==post.last &&
                    ram[0x90e]==post.aux && ram[0x90f]==post.save_mode &&
                    ram[0x910]==post.save_aux && ram[0x8b8]==post.input);
                unsigned index=post.pc==0xd3bc?0u:post.pc==0xd3ab?1u:
                    post.pc==0xd41a?2u:3u;
                ++dispatch[index];
            }
            if (observed && host.cpu.pc==(uint16_t)(0xd3abu+delta)) {
                collision_expected=true; collision_mode_expected=host.cpu.a;
                collision_y_expected=host.cpu.a==5u?0:ram[0xe3a+shadow];
                ++collision_mode;
            }
            if (observed && host.cpu.pc==(uint16_t)(0xd41au+delta) && ram[0xdb]) {
                collision_expected=true; collision_y_expected=ram[0xe3a+shadow];
                uint8_t y=collision_y_expected;
                if (!(ram[0xeba+shadow]&1u) && y<0xdeu) {
                    collision_mode_expected=y<0xaau?14u:13u; ++collision_direct;
                } else {
                    uint8_t x=ram[0xe7a+shadow],index=24,v;
                    if (x==0xffu) collision_mode_expected=0xff;
                    else {
                        unsigned iterations=0;
                        for (;;) {
                            assert(iterations++<128);
                            assert(theron_v1_scene_cold_bus_read(&host.bus,
                                (uint16_t)(0xd5a8u+delta+index),&v));
                            if (x<v) break;
                            index=(uint8_t)(index-2u);
                        }
                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                            (uint16_t)(0xd5a7u+delta+index),&v));
                        collision_mode_expected=(v&0x80u)?
                            (ram[0xe1c+shadow]?(v&0x7fu):6u):v;
                    }
                    ++collision_lookup;
                }
            }
            if ((stopped_reset || stopped_done) && host.cpu.pc==(uint16_t)(0xd2ffu+delta)) {
                if (stopped_done) assert(line.master.elapsed_master-done_start==7u*3u);
                else assert(ram[0x90d]==0 && ram[0x920]==0 &&
                    ram[0xe7a+shadow]==reset_x && ram[0xe3a+shadow]==reset_y &&
                    ram[0xeba+shadow]==reset_flags);
                break;
            }
            if (observed && !post_started && host.cpu.pc==(uint16_t)(0xd479u+delta)) {
                assert(!collision_started); collision_started=true;
                if (collision_expected)
                    assert(ram[0x90d]==collision_mode_expected &&
                        ram[0xe3a+shadow]==collision_y_expected);
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                collision_ce=(uint8_t)((ram[0xe3a+shadow]>>1u)|
                    ((ram[0xeba+shadow]&1u)<<7u));
                /* Test-only mode zero allows the nested default helper to
                 * return; unmodified modes exercise the table path. */
                if (pos&1u) ram[0x90d]=0;
            }
            if (!post_started && collision_started && host.cpu.pc==(uint16_t)(0xd48eu+delta)) {
                assert(!search_started); search_started=true; ++collision_return;
                assert(ram[0xce]==collision_ce && ram[0x90e]==0 && host.cpu.a==0x50);
                /* Controlled CD values exercise both source compare outcomes
                 * after the original default check has returned. */
                ram[0xcd]=(pos%3u==0 && collision_ce)?(uint8_t)(collision_ce-1u):0xff;
            }
            if (!post_started && search_started && host.cpu.pc==(uint16_t)(0xd4a3u+delta)) {
                assert(ram[0xce]==collision_ce && ram[0x90e]==0x13 && host.cpu.a==0x50);
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                /* Exercise the saved-A/TII path with a controlled comparison
                 * input after the original second check. */
                ram[0xcd]=(dir&1u)?0xff:collision_ce;
                search_saved=(uint8_t)(ram[0xcd]-collision_ce);
            }
            if (!post_started && search_started && host.cpu.pc==(uint16_t)(0xd4bcu+delta)) {
                ++search_recheck;
                assert(ram[0xce]==collision_ce && ram[0x90e]==0x12 && host.cpu.a==0x50);
                assert(ram[0xcb]==0 && ram[0xcc]==0x13 &&
                    ram[0x100u|((host.cpu.sp+1u)&255u)]==search_saved);
                ram[0xcd]=0; /* source comparison now takes the borrow path */
                unsigned slot=0x100u|((host.cpu.sp+2u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
            }
            if (!post_started && search_started && host.cpu.pc==(uint16_t)(0xd4e9u+delta)) {
                if (ram[0xce]==search_saved) ++search_borrow_exit;
            }
            if (!post_started && search_started && host.cpu.pc==(uint16_t)(0xd4e6u+delta)) {
                assert(ram[0x90d]==0 && ram[0x90e]==0x13);
            }
            if (!post_started && search_started && host.cpu.pc==(uint16_t)(0xd4dfu+delta)) {
                ++search_tail;
                assert(ram[0xce]==search_saved);
            }
            if (search_started && (host.cpu.pc==(uint16_t)(0xd3b8u+delta) ||
                host.cpu.pc==(uint16_t)(0xd3c6u+delta) ||
                host.cpu.pc==(uint16_t)(0xd2ffu+delta))) {
                assert(host.cpu.a==1 || host.cpu.a==0x50);
                if (host.cpu.pc==(uint16_t)(0xd2ffu+delta)) {
                    search_finished=true; ++search_exit; break;
                }
                /* Test-only zero collision result selects the actual
                 * post-collision dispatch. Direction 1 selects X=2 and
                 * the original $D46F table selects Y=2. */
                host.cpu.a=0; host.cpu.p=(uint8_t)((host.cpu.p&~0x82u)|2u);
                post_started=true;
                unsigned variant=post_cases++%4u;
                post_value=(uint8_t)(variant==0u?1u:variant==1u?0u:0xffu);
                if (variant==3u) post_value=0x80u;
                ram[0xc9]=post_value;
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd3c8u+delta)) {
                ram[0x8b8]=post_value==0x80u?0u:0x10u;
                post_saved[0]=ram[0x90d]; post_saved[1]=ram[0x90e];
                /* The final TII length byte is checked before any write. */
                unsigned offset=3u*8192u+((0xd3ceu+delta)&8191u);
                uint64_t ticks=line.master.elapsed_master;
                uint8_t prior_lo=ram[0x90f],prior_hi=ram[0x910];
                cd[offset]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                cd[offset]^=1u;
                assert(host.cpu.pc==(uint16_t)(0xd3c8u+delta) &&
                    ram[0x90f]==prior_lo && ram[0x910]==prior_hi &&
                    line.master.elapsed_master==ticks);
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd3e5u+delta)) {
                /* Exercise the alternate direction table branch and the
                 * source TII restore before its nested collision call. */
                ram[0x90d]=0x34; ram[0x90e]=0x56;
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd3ecu+delta)) {
                assert(ram[0x90d]==post_saved[0] && ram[0x90e]==post_saved[1]);
                post_called=true;
            }
            if (post_called && host.cpu.pc==(uint16_t)(0xd4ecu+delta)) {
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                assert(ram[slot]==(uint8_t)(0xd3eeu+delta));
                assert(ram[0x100u|((host.cpu.sp+2u)&255u)]==(uint8_t)((0xd3eeu+delta)>>8));
            }
            if (post_called && host.cpu.pc==(uint16_t)(0xd4efu+delta)) {
                assert(host.cpu.a==post_saved[0]);
                ++post_restore; search_finished=true; ++search_exit; break;
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd407u+delta)) {
                assert(post_value==1u && ram[0x90f]==post_saved[0] &&
                    ram[0x910]==post_saved[1]);
                assert(host.cpu.a==1 && host.cpu.x==2 && host.cpu.y==2);
                assert(ram[0x100u|((host.cpu.sp+1u)&255u)]==(uint8_t)(0xd3e0u+delta));
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd408u+delta))
                assert(ram[0x100u|((host.cpu.sp+1u)&255u)]==2);
            if (post_started && host.cpu.pc==(uint16_t)(0xd40bu+delta))
                assert(ram[0x90d]==1 && host.cpu.x==2);
            if (post_started && host.cpu.pc==(uint16_t)(0xd479u+delta)) {
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                assert(ram[slot]==(uint8_t)(0xd40du+delta));
                assert(ram[0x100u|((host.cpu.sp+2u)&255u)]==(uint8_t)((0xd40du+delta)>>8));
                assert(ram[0x100u|((host.cpu.sp+3u)&255u)]==2);
                ram[0x100u|((host.cpu.sp+4u)&255u)]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[0x100u|((host.cpu.sp+4u)&255u)]^=1u;
                ++post_action; action_entered=true;
                /* Controlled mode zero exercises the original nested
                 * collision implementation instead of its table path. */
                ram[0x90d]=0;
            }
            if (action_entered && host.cpu.pc==(uint16_t)(0xd40eu+delta)) {
                assert(host.cpu.a!=0);
                assert(ram[0x100u|((host.cpu.sp+1u)&255u)]==2);
                unsigned slot=0x100u|((host.cpu.sp+2u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                ++action_return;
                retry=(post_cases&4u)!=0u;
                if (retry) {
                    /* Exercise the source's zero-result retry. The next
                     * original table lookup sees an empty entry. */
                    host.cpu.a=0; host.cpu.p=(uint8_t)((host.cpu.p&~0x82u)|2u);
                    ram[0xc9]=0;
                }
            }
            if (action_entered && host.cpu.pc==(uint16_t)(0xd411u+delta)) {
                assert(retry && host.cpu.x==2); ++action_retry;
            }
            if (action_entered && host.cpu.pc==(uint16_t)(0xd414u+delta)) {
                assert(!retry && host.cpu.x==2); ++action_success;
            }
            if (post_started && host.cpu.pc==(uint16_t)(0xd3e1u+delta)) {
                if (action_entered) {
                    assert(host.cpu.a==(retry?0u:1u));
                    assert(((host.cpu.p&2u)!=0)==retry);
                } else {
                    assert(post_value!=1u && host.cpu.a==0 && (host.cpu.p&2u));
                    ++post_empty;
                }
                search_finished=true; ++search_exit; break;
            }
            if (observed && host.cpu.pc==(uint16_t)(0xd419u+delta)) {
                unsigned slot=0x100u|((host.cpu.sp+1u)&255u);
                ram[slot]^=1u;
                TheronV1NativeGameDirection bad=owner;
                assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
                ram[slot]^=1u;
                stopped_done=true; done_start=line.master.elapsed_master;
            }
            if (observed && host.cpu.pc==(uint16_t)(0xd440u+delta)) {
                stopped_reset=true;
                reset_x=ram[0xe7a+shadow]<0x2eu?0x2eu:ram[0xe7a+shadow];
                reset_y=ram[0xe3a+shadow]; reset_flags=ram[0xeba+shadow];
                if ((reset_flags&1u) || reset_y>=0xdeu) { reset_y=0xde; reset_flags=0; }
            }
            r=theron_v1_native_game_direction_step(&owner,10000);
            if (r==THERON_GAME_DIRECTION_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
                r=THERON_GAME_DIRECTION_STEP;
            }
        }
        assert(host.bus.mpr[3]==0x6b && host.bus.mpr[6]==0x6b);
        if (!called) assert(ram[0x911]==expected.last_2911);
        if (!called) assert(ram[0x920]==(reset_applied?0u:expected.phase_2920));
        assert(ram[0x921]==expected.step_2921);
        assert(ram[0x91e]==expected.tmp_291e && ram[0x91f]==expected.tmp_291f);
        if (!entered) {
            assert(route==THERON_DIRECTION_ZERO_RETURN && r==THERON_GAME_DIRECTION_RETURN);
            assert(line.master.elapsed_master-before==112u*3u && ram[0x927]==0x46);
        } else {
            if (display_route==THERON_DIRECTION_DISPLAY_DONE) ++display_done;
            else if (call.stage==1u) ++sub_nested;
            else ++sub_direct;
            if (!(r==THERON_GAME_DIRECTION_RETURN ||
                  (r==THERON_GAME_DIRECTION_STEP && (stopped_reset || stopped_done || search_finished))))
                fprintf(stderr,"failure r=%d pc=%04x sp=%02x p=%02x dir=%u phase=%u pos=%u post=%d\n",
                    r,host.cpu.pc,host.cpu.sp,host.cpu.p,dir,phase,pos,post_started);
            assert(r==THERON_GAME_DIRECTION_RETURN ||
                (r==THERON_GAME_DIRECTION_STEP && (stopped_reset || stopped_done || search_finished)));
            if (called && !table_active) assert(observed);
            if (!called) assert(ram[0x8b8]==pad.input_28b8 && ram[0x912]==expected.last_dirs_2912);
            if (display_route==THERON_DIRECTION_DISPLAY_DONE && !called) {
                assert(ram[0xe7a+shadow]==sprites.x_low[0] &&
                    ram[0xe3a+shadow]==sprites.y_low[0] && ram[0xeba+shadow]==sprites.flags[0]);
            }
            assert(ram[0x927]==(r==THERON_GAME_DIRECTION_RETURN?0x47:0x46));
        }
        if (r==THERON_GAME_DIRECTION_RETURN) {
            assert(host.cpu.sp==0xf2 && host.cpu.pc==(source.jp?0x4720u:0x4726u));
            uint8_t opcode,relative;
            assert(theron_v1_scene_cold_bus_read(&host.bus,host.cpu.pc,&opcode) && opcode==0x80);
            assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(host.cpu.pc+1u),&relative)
                && relative==6);
        }
    }
    assert(display_done && sub_direct && sub_nested && sub_return && sub_reset &&
        sub_call && table && helper && nested_check && collision_mode &&
        post_action && post_empty && post_restore && action_return && action_retry &&
        action_success && table_entries && table_headers && table_records && table_empty &&
        table_zero && table_negative && root_returns && collision_direct && collision_lookup && collision_return && search_recheck && search_exit && search_tail && search_borrow_exit && dispatch[0] && dispatch[1] && dispatch[2] && dispatch[3]);
    /* Nonzero mode calls the existing $D2F9 refresh owner and returns
     * through the original $D27E/$D2EA path. */
    ram[0]=0x68; ram[0x90d]=1; ram[0xe02+shadow]=1;
    host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
    TheronV1NativeGameDirection nonzero={0};
    assert(theron_v1_native_game_direction_begin(&nonzero,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    TheronV1NativeGameDirectionResult nr=THERON_GAME_DIRECTION_STEP;
    bool saw_call=false,saw_return=false;
    for (unsigned i=0;nr==THERON_GAME_DIRECTION_STEP;i++) {
        assert(i<100);
        if (host.cpu.pc==(uint16_t)(0xd2f9u+delta)) saw_call=true;
        if (host.cpu.pc==(uint16_t)(0xd27eu+delta)) saw_return=true;
        nr=theron_v1_native_game_direction_step(&nonzero,10000);
    }
    assert(nr==THERON_GAME_DIRECTION_RETURN && host.cpu.pc==(source.jp?0x4720u:0x4726u));
    assert(saw_call && saw_return && host.cpu.sp==0xf2 && ram[0x90d]==1 && host.bus.mpr[3]==0x6b);
    /* A completed handoff is stable, and a damaged popped frame is rejected. */
    uint64_t returned_ticks=line.master.elapsed_master;
    assert(theron_v1_native_game_direction_step(&nonzero,10000)==THERON_GAME_DIRECTION_RETURN);
    assert(line.master.elapsed_master==returned_ticks);
    ram[0x1f1]^=1u;
    TheronV1NativeGameDirection bad_return=nonzero;
    assert(theron_v1_native_game_direction_step(&bad_return,10000)==THERON_GAME_DIRECTION_ERROR);
    ram[0x1f1]^=1u;
    /* The nonzero entry can also reach the source table through the
     * nested $D312/$D4EC path. The table bytes remain in the original bank. */
    ram[0xe02+shadow]=0; ram[0xe04+shadow]=0; ram[0x925]=0;
    ram[0xdfa+shadow]=0; ram[0x90e]=0;
    host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
    TheronV1NativeGameDirection nested_nonzero={0};
    assert(theron_v1_native_game_direction_begin(&nested_nonzero,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    bool nested_table=false, nested_return=false;
    nr=THERON_GAME_DIRECTION_STEP;
    for (unsigned i=0;nr==THERON_GAME_DIRECTION_STEP;i++) {
        assert(i<200);
        if (host.cpu.pc==(uint16_t)(0xd515u+delta)) {
            assert(host.cpu.a==1); nested_table=true;
        }
        if (nested_table && host.cpu.pc==(uint16_t)(0xd328u+delta)) {
            nested_return=true; break;
        }
        nr=theron_v1_native_game_direction_step(&nested_nonzero,10000);
    }
    assert(nested_table && nested_return);
    ram[0x90d]=0;
    /* Crossed caller frames and changed live source must be rejected. */
    ram[0x1f1]^=1u;
    host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
    TheronV1NativeGameDirection rejected={0};
    assert(!theron_v1_native_game_direction_begin(&rejected,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    ram[0x1f1]^=1u;
    cd[3u*8192u+((0xd26bu+delta)&8191u)]^=1u;
    assert(!theron_v1_native_game_direction_begin(&rejected,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    cd[3u*8192u+((0xd26bu+delta)&8191u)]^=1u;
    const unsigned callee_offsets[]={0xd4ecu,0xd588u,0xd328u,0xd34du,0xd353u,0xd3bcu,0xd419u,0xd479u,0xd48eu,0xd4e9u,0xd4a3u,0xd4bcu,0xd3c8u,0xd3f9u,0xd407u,0xd515u,0xd530u,0xd579u,0xd587u};
    for (unsigned i=0;i<sizeof callee_offsets/sizeof callee_offsets[0];i++) {
        unsigned offset=3u*8192u+((callee_offsets[i]+delta)&8191u);
        cd[offset]^=1u;
        assert(!theron_v1_native_game_direction_begin(&rejected,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        cd[offset]^=1u;
    }
    /* A source change after begin must fail before the translated operation
     * alters the CPU or advances the master clock. Test opcode and operand. */
    for (unsigned byte=0;byte<2;byte++) {
        host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0x51,0,0,0x04,0xf0};
        TheronV1NativeGameDirection live={0};
        assert(theron_v1_native_game_direction_begin(&live,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        unsigned offset=3u*8192u+((0xd26bu+delta+byte)&8191u);
        uint64_t ticks=line.master.elapsed_master;
        cd[offset]^=1u;
        assert(theron_v1_native_game_direction_step(&live,10000)==THERON_GAME_DIRECTION_ERROR);
        cd[offset]^=1u;
        assert(host.cpu.pc==(uint16_t)(0xd26bu+delta) && host.cpu.a==0x51 &&
            line.master.elapsed_master==ticks);
    }
    /* The timed joypad calls this owner inside the IRQ handler. An
     * interruptible entry would require separate IRQ arbitration. */
    host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x00,0xf0};
    assert(!theron_v1_native_game_direction_begin(&rejected,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x0c,0xf0};
    TheronV1NativeGameDirection owner={0};
    assert(!theron_v1_native_game_direction_begin(&owner,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
    /* The original caller resumes at $4720/$4726 after the direction
     * RTS. Exercise both no-change exits and the map/JSR handoff with
     * controlled work RAM and the authenticated original instructions. */
    for (unsigned scenario=0;scenario<5;scenario++) {
        memset(ram,0,8192);
        ram[0]=0x68;
        ram[0x1f1]=source.jp?0x1f:0x25; ram[0x1f2]=0x47;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x81));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
        host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
        TheronV1NativeGameDirection caller={0};
        assert(theron_v1_native_game_direction_begin(&caller,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeGameDirectionResult cr=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;cr==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200);
            cr=theron_v1_native_game_direction_step(&caller,10000);
        }
        assert(cr==THERON_GAME_DIRECTION_RETURN);
        assert(theron_v1_native_game_direction_continue_caller(&caller));
        assert(!theron_v1_native_game_direction_continue_caller(&caller));
        /* $28B8, $291D, $2E06/$2E07 and live shadow values. */
        const uint8_t input[]={0,0x12,1,1,1};
        ram[0x8b8]=input[scenario];
        ram[0x91d]=scenario==3?1:0;
        ram[0x90c]=0;
        ram[0xe06+shadow]=scenario==4?1:0;
        ram[0xeba+shadow]=1; ram[0xe3a+shadow]=0x85;
        ram[0xe7a+shadow]=0x73;
        cr=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;cr==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200);
            cr=theron_v1_native_game_direction_step(&caller,10000);
        }
        bool call=scenario==1 || scenario==2 || scenario==4;
        assert(cr==(call?THERON_GAME_DIRECTION_CALLER_CALL:THERON_GAME_DIRECTION_CALLER_RETURN));
        if (call) {
            assert(host.cpu.pc==0xcc4d && host.cpu.sp==0xf0);
            assert(ram[0x1f1]==(source.jp?0x74:0x7a) && ram[0x1f2]==0x47);
            assert(host.bus.mpr[3]==0x6b && host.bus.mpr[6]==0x6d);
            assert(ram[0xcb]==(scenario==1?0:1));
            assert(ram[0xc7]==0xc2 && ram[0xc9]==0x73);
            assert(ram[0x90c]==(scenario==1?1:0));
        } else {
            assert(host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf2);
            assert(ram[0x91d]==(scenario==3?1:0));
            assert(host.bus.mpr[3]==0x6b && host.bus.mpr[6]==0x6b);
        }
        if (scenario==1) {
            TheronV1NativeGameDirection bad=caller;
            ram[0x1f1]^=1u;
            assert(theron_v1_native_game_direction_step(&bad,10000)==THERON_GAME_DIRECTION_ERROR);
            ram[0x1f1]^=1u;
        }
    }
    /* The no-direction prefix reaches the same caller with only the
     * IRQ's JSR frame. Exercise both idle return and a new input call. */
    for (unsigned scenario=0;scenario<3;scenario++) {
        memset(ram,0,8192);
        ram[0]=0x68;
        ram[0x1f1]=source.jp?0x4e:0x51; ram[0x1f2]=0x43;
        ram[0x8b8]=scenario==1?0x12:0;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x74));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6d));
        host.cpu=(TheronV1ColdCpu){source.jp?0x4728u:0x472eu,1,0,0,0x15,0xf0};
        TheronV1NativeGameDirection post={0};
        if (scenario==2) {
            ram[0x1f1]^=1u;
            assert(!theron_v1_native_game_direction_begin_post(&post,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
            continue;
        }
        assert(theron_v1_native_game_direction_begin_post(&post,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeGameDirectionResult r=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200);
            r=theron_v1_native_game_direction_step(&post,10000);
        }
        assert(r==(scenario==1?THERON_GAME_DIRECTION_CALLER_CALL:THERON_GAME_DIRECTION_CALLER_RETURN));
        if (scenario==0) {
            assert(host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf0u);
            assert(theron_v1_native_game_direction_continue_irq_return(&post));
            assert(!theron_v1_native_game_direction_continue_irq_return(&post));
            r=theron_v1_native_game_direction_step(&post,10000);
            assert(r==THERON_GAME_DIRECTION_STEP);
            r=theron_v1_native_game_direction_step(&post,10000);
            assert(r==THERON_GAME_DIRECTION_IRQ_RETURN);
            assert(host.cpu.pc==(source.jp?0x434fu:0x4352u) && host.cpu.sp==0xf2u);
        }
    }
    /* The US idle path can return through the IRQ with scene banks mapped. */
    if (!source.jp) {
        for (unsigned scenario=0;scenario<16;scenario++) {
            unsigned variant=scenario/4u, mode=scenario%4u;
            memset(ram,0,8192);
            ram[0]=0x68;
            const uint8_t frame[]={0x51,0x43,0x69,variant?0x77:0x78,0x01,0x93,0x93,0x80};
            memcpy(ram+0x1e9,frame,sizeof frame);
            assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,variant?0x77:0x78));
            assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,4,variant==3?0x40:variant?0x78:0x79));
            assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,variant==3?0x41:variant==2?0x72:variant?0x71:0x69));
            assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x69));
            host.cpu=(TheronV1ColdCpu){0x472e,1,1,0x93,0x05,0xe8};
            if (mode==1 || mode==2) ram[0x1e9+mode+1]^=1u;
            if (mode==3) ram[0x8b8]=0x12;
            TheronV1NativeGameDirection post={0};
            bool ok=theron_v1_native_game_direction_begin_post(&post,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH);
            assert(ok==(mode==0 || mode==3));
            if (!ok) continue;
            TheronV1NativeGameDirectionResult r=THERON_GAME_DIRECTION_STEP;
            for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
                assert(i<200);
                r=theron_v1_native_game_direction_step(&post,10000);
            }
            if (mode==3) {
                assert(r==THERON_GAME_DIRECTION_CALLER_CALL);
                assert(host.cpu.pc==0xcc4du && host.cpu.sp==0xe6u);
                continue;
            }
            assert(r==THERON_GAME_DIRECTION_CALLER_RETURN);
            assert(host.cpu.pc==0x4783u && host.cpu.sp==0xe8u);
            assert(theron_v1_native_game_direction_continue_irq_return(&post));
            r=theron_v1_native_game_direction_step(&post,10000);
            assert(r==THERON_GAME_DIRECTION_STEP);
            r=theron_v1_native_game_direction_step(&post,10000);
            assert(r==THERON_GAME_DIRECTION_IRQ_RETURN);
            assert(host.cpu.pc==0x4352u && host.cpu.sp==0xeau);
        }
    }
    /* The captured US IRQ restores $D342 with the outer scene frame.
     * The far trampoline may reach $6B:$D1CC, whose body is separately owned. */
    if (!source.jp) {
        memset(ram,0,8192);
        ram[0]=0x68;
        const uint8_t frame[]={0x27,0x46,0x69,0x02,0x41};
        memcpy(ram+0x1fb,frame,sizeof frame);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x74));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,4,0x79));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,0x70));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6d));
        host.cpu=(TheronV1ColdCpu){0xd342,0,1,0,0x02,0xfa};
        TheronV1NativePoseFar far={0}; unsigned cycles=0;
        ram[0x1fb]^=1u;
        assert(!theron_v1_native_scene_resume_far_begin(&host.bus,&host.cpu,&far,&cycles));
        ram[0x1fb]^=1u;
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={.timed=&timed,.bound=true,.sample=command_sample,
            .direction_source=source,.direction_enabled=true,.scene_main_waiting=true};
        game.irq_return.returned=true;
        game.scene_main_resume_pc=0x4067u;
        game.scene_main_resume_sp=0xfdu;
        uint16_t vector=0;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_main_waiting && !game.irq_return.returned);
        assert(game.scene_main_resume_pc==0x4067u && game.scene_main_resume_sp==0xfdu);
        assert(host.cpu.pc==0x45e3u && host.cpu.sp==0xf8u);
        for(unsigned i=0;host.cpu.pc!=0xd1ccu;i++) {
            assert(i<100u);
            int r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
        }
        assert(game.scene_main_waiting && game.scene_main_resume_pc==0x4067u &&
            game.scene_main_resume_sp==0xfdu);
        /* Finish a zero-state source branch, then the original outstanding
         * boundary must still be present until its own PC/SP is reached. */
        TheronV1ColdCpu saved_cpu=host.cpu;
        TheronV1NativeGameTimed saved_game=game;
        uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
        ram[0x928]=0; ram[0x923]=0;
        for(unsigned i=0;game.pose_far.phase;i++) {
            assert(i<100u);
            int r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME);
        }
        assert(host.cpu.pc==0xd347u && game.scene_main_waiting);
        assert(game.scene_main_resume_pc==0x4067u && game.scene_main_resume_sp==0xfdu);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_MAIN_CALL);
        assert(!theron_v1_native_game_timed_scene_main_resume(&game,host.cpu.p));
        host.cpu=saved_cpu; memcpy(ram,saved_ram,sizeof saved_ram);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
        game=saved_game;
        far=game.pose_far;
        assert(far.caller==0xd342u && far.saved_mpr6==0x6du && far.phase==2u);
        assert(host.cpu.pc==0xd1ccu && host.bus.mpr[6]==0x6bu);
        /* The frame and instructions are authentic. Controlled RAM below
         * exercises each source branch without assuming live game values. */
        TheronV1ColdCpu entry=host.cpu;
        assert(host.cpu.sp==0xf5u);
        ram[0x1f6]^=1u;
        assert(!theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        ram[0x1f6]^=1u;
        ram[0x928]=0; ram[0x923]=0;
        const uint16_t pcs[]={0xd1cc,0xd1cf,0xd1eb,0xd1ee,0xd22e};
        const unsigned ticks[]={5,4,5,4,7};
        for(unsigned j=0;j<sizeof pcs/sizeof pcs[0];j++) {
            assert(host.cpu.pc==pcs[j]);
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
            assert(cycles==ticks[j]);
        }
        assert(host.cpu.pc==0x4628u && host.cpu.sp==0xf7u);
        host.cpu=entry; ram[0x928]=1; ram[0xe7b]=0x1c;
        for(unsigned j=0;j<5;j++)
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        assert(host.cpu.pc==0xd1e6u);
        assert(!theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        host.cpu=entry; ram[0xe7b]=0; ram[0xebb]=0;
        for(unsigned j=0;j<8;j++)
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        assert(host.cpu.pc==0xd1e6u);
        host.cpu=entry; ram[0xebb]=1; ram[0xe3b]=0x18;
        for(unsigned j=0;j<11;j++)
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        assert(host.cpu.pc==0xd1ebu);
        ram[0x923]=1;
        for(unsigned j=0;j<2;j++)
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        assert(host.cpu.pc==0xd1f0u);
        /* The observed nonzero $2923 enters $D1F0. Remaining values are
         * controlled to exercise the stack and mapper, including wraparound. */
        host.cpu=entry; ram[0x928]=0; ram[0x923]=2;
        ram[0x90d]=3; ram[0x925]=0xff;
        const uint16_t tail_pcs[]={0xd1cc,0xd1cf,0xd1eb,0xd1ee,0xd1f0,0xd1f3,
            0xd1f4,0xd1f7,0xd1fa,0xd1fc,0xd1fe,0x44ed,0x44ee,0x44ef,0x44f0,
            0x44f2,0x44f4,0x44f5,0x44f6,0xd201,0xd204};
        for(unsigned j=0;j<sizeof tail_pcs/sizeof tail_pcs[0];j++) {
            assert(host.cpu.pc==tail_pcs[j]);
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        }
        assert(ram[0x925]==0 && ram[0x1f5]==3 && host.bus.mpr[3]==0x6b);
        assert(host.cpu.y==3 && host.cpu.sp==0xf4);
        uint8_t selected=0;
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x7805,&selected));
        assert(host.cpu.a==selected && host.cpu.pc==0xd207u);
        assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,false,&far,&cycles));
        assert(host.cpu.pc==(selected?0xd209u:0xd20du));
    }
    /* The $CC4D pending-input owner runs on the mapped original $6D
     * bank. The queue handoff keeps the JSR frame on the live stack.
     * Poison unused MPR4/5 for all nested branches. */
    uint8_t saved4=host.bus.mpr[4], saved5=host.bus.mpr[5];
    assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,4,0x40));
    assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,0x41));
    for (unsigned scenario=0;scenario<5;scenario++) {
        memset(ram,0,8192);
        ram[0]=0x68;
        ram[0x1f1]=source.jp?0x1f:0x25; ram[0x1f2]=0x47;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x81));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
        host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
        TheronV1NativeGameDirection o={0};
        assert(theron_v1_native_game_direction_begin(&o,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        TheronV1NativeGameDirectionResult r=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200); r=theron_v1_native_game_direction_step(&o,10000);
        }
        assert(r==THERON_GAME_DIRECTION_RETURN);
        assert(theron_v1_native_game_direction_continue_caller(&o));
        ram[0x8b8]=1; ram[0x91d]=0; ram[0xe06+shadow]=0;
        r=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200); r=theron_v1_native_game_direction_step(&o,10000);
        }
        assert(r==THERON_GAME_DIRECTION_CALLER_CALL && host.cpu.pc==0xcc4d);
        if (!scenario) {
            TheronV1NativeGameDirection bad=o;
            unsigned offset=5u*8192u+(0xcc4du&8191u);
            cd[offset]^=1u;
            assert(!theron_v1_native_game_direction_continue_pending(&bad));
            cd[offset]^=1u;
            ram[0x1f1]^=1u;
            assert(!theron_v1_native_game_direction_continue_pending(&bad));
            ram[0x1f1]^=1u;
            uint8_t m=host.bus.mpr[6]; host.bus.mpr[6]^=1u;
            assert(!theron_v1_native_game_direction_continue_pending(&bad));
            host.bus.mpr[6]=m;
        }
        assert(theron_v1_native_game_direction_continue_pending(&o));
        assert(!theron_v1_native_game_direction_continue_pending(&o));
        ram[0xe06+shadow]=scenario?0x22:0;
        ram[0xe07+shadow]=0x33;
        ram[0xcb]=scenario==1?1:0;
        ram[0xe02+shadow]=scenario==2?1:0;
        ram[0xe04+shadow]=scenario==3?1:0;
        ram[0x922]=0x10; ram[0x923]=0x20;
        r=THERON_GAME_DIRECTION_STEP;
        for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
            assert(i<200); r=theron_v1_native_game_direction_step(&o,10000);
        }
        if (!scenario) {
            assert(r==THERON_GAME_DIRECTION_PENDING_QUEUE && host.cpu.pc==0xcc80 &&
                host.cpu.sp==0xf0);
            TheronV1ColdCpu at_queue=host.cpu;
            for (unsigned q=0;q<3;q++) {
                TheronV1NativeGameDirection queue=o;
                host.cpu=at_queue;
                ram[0x909]=1; ram[0x908]=q?2:1;
                ram[0xcd]=q==1?0x20:0;
                if (!q) {
                    TheronV1NativeGameDirection bad=queue;
                    unsigned off=5u*8192u+(0xcc80u&8191u);
                    cd[off]^=1u;
                    assert(!theron_v1_native_game_direction_continue_queue(&bad));
                    cd[off]^=1u;
                    ram[0x1f1]^=1u;
                    assert(!theron_v1_native_game_direction_continue_queue(&bad));
                    ram[0x1f1]^=1u;
                }
                assert(theron_v1_native_game_direction_continue_queue(&queue));
                assert(!theron_v1_native_game_direction_continue_queue(&queue));
                uint64_t ticks=line.master.elapsed_master;
                TheronV1NativeGameDirectionResult qr=THERON_GAME_DIRECTION_STEP;
                for (unsigned i=0;qr==THERON_GAME_DIRECTION_STEP;i++) {
                    assert(i<30);
                    qr=theron_v1_native_game_direction_step(&queue,10000);
                }
                if (!q) {
                    assert(qr==THERON_GAME_DIRECTION_CALLER_RETURN &&
                        host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf2);
                    assert(line.master.elapsed_master==ticks+99u);
                } else {
                    assert(qr==(q==1?THERON_GAME_DIRECTION_QUEUE_DIRECTION:
                        THERON_GAME_DIRECTION_QUEUE_STILL));
                    assert(host.cpu.pc==(q==1?0xcc8cu:0xcc9eu) && host.cpu.sp==0xf0);
                    assert(host.cpu.x==1 && line.master.elapsed_master==ticks+(q==1?54u:60u));
                    TheronV1ColdCpu render_cpu=host.cpu;
                    for (unsigned k=0;k<(q==1?1u:80u);k++) {
                        TheronV1NativeGameDirection render=queue;
                        host.cpu=render_cpu;
                        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,0x81));
                        ram[0x909]=1; ram[0x908]=2; ram[0xcd]=q==1?0x20:0;
                        ram[0xcb]=k==0?0:k==1?1:k==2?4:k==3?8:k==4?4:k==5 || k==7?8:2;
                        if (k>=8) ram[0xcb]=k&1u?8:4;
                        ram[0xc7]=k>=8?(uint8_t)(((k-8u)/2u)*4u):k==5?0x90:0x10;
                        ram[0xc9]=k==2 || k==3?0x20:0x12;
                        ram[0x911]=0x6a;
                        ram[0x905]=0; ram[0x8fd]=0; ram[0x901]=0;
                        if (!k) {
                            TheronV1NativeGameDirection bad=render;
                            unsigned off=5u*8192u+(0xcc9eu&8191u);
                            cd[off]^=1u;
                            assert(!theron_v1_native_game_direction_continue_render(&bad));
                            cd[off]^=1u;
                            ram[0x1f1]^=1u;
                            assert(!theron_v1_native_game_direction_continue_render(&bad));
                            ram[0x1f1]^=1u;
                        }
                        assert(theron_v1_native_game_direction_continue_render(&render));
                        qr=THERON_GAME_DIRECTION_STEP;
                        for (unsigned i=0;qr==THERON_GAME_DIRECTION_STEP;i++) {
                            assert(i<200);
                            qr=theron_v1_native_game_direction_step(&render,10000);
                        }
                        if (q==2 && (k==4 || k==7 || k>=8)) {
                            assert(qr==THERON_GAME_DIRECTION_RENDER_DIVIDE);
                            assert(host.cpu.pc==(source.jp?0x5a74:0x5a76) &&
                                host.cpu.sp==0xec && host.cpu.a==9 && host.cpu.x==(ram[0xc7]>>2u) &&
                                host.cpu.y==0);
                            assert(ram[0x1ed]==0xc5 && ram[0x1ee]==0xcc);
                            unsigned dividend=ram[0xc7]>>2u;
                            TheronV1NativeGameDirection bad=render;
                            if (k==4) {
                                unsigned off=(0x5a74u+(source.jp?0u:2u))&8191u;
                                cd[off]^=1u;
                                assert(!theron_v1_native_game_direction_continue_divide(&bad));
                                cd[off]^=1u;
                                ram[0x1ed]^=1u;
                                assert(!theron_v1_native_game_direction_continue_divide(&bad));
                                ram[0x1ed]^=1u;
                            }
                            assert(theron_v1_native_game_direction_continue_divide(&render));
                            assert(!theron_v1_native_game_direction_continue_divide(&render));
                            qr=THERON_GAME_DIRECTION_STEP;
                            for (unsigned i=0;qr==THERON_GAME_DIRECTION_STEP;i++) {
                                assert(i<1000);
                                qr=theron_v1_native_game_direction_step(&render,10000);
                            }
                            assert(qr==THERON_GAME_DIRECTION_CALLER_RETURN &&
                                host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf2);
                            assert(ram[0x905]==dividend/9u+7u && ram[0x909]==2);
                            assert(ram[0x0d]==dividend%9u && ram[0x0b]==dividend%9u &&
                                ram[0x11]==9 && ram[0x13]==0xff);
                            assert(ram[0x8fd]==ram[0xc7] && ram[0x901]==ram[0xc9]);
                        } else {
                            assert(qr==THERON_GAME_DIRECTION_CALLER_RETURN &&
                                host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf2);
                            if (q==1) {
                                assert(host.bus.mpr[3]==0x6b && ram[0x909]==2);
                                assert(ram[0x905]==cd[3u*8192u+((source.jp?0x7a10u:0x7a1eu)&8191u)+2u]);
                            } else if (k==1 || k==2 || k==3 || k==5) {
                                assert(ram[0x909]==2 && ram[0x8fd]==ram[0xc7] &&
                                    ram[0x901]==ram[0xc9]);
                                assert(ram[0x905]==(k==1?0x6a:k==2?0x53:0x54));
                            } else assert(ram[0x909]==1 && ram[0x905]==0);
                        }
                    }
                }
            }
        } else {
            assert(r==THERON_GAME_DIRECTION_CALLER_RETURN &&
                host.cpu.pc==(source.jp?0x477du:0x4783u) && host.cpu.sp==0xf2);
            if (scenario==2 || scenario==3) {
                assert(ram[0x922]==0x11 && ram[0x923]==0x21);
                assert(ram[0xe7a+shadow]==0x22 && ram[0xe3a+shadow]==0x33);
                assert(ram[0xe06+shadow]==0);
                assert(ram[(scenario==2?0xe03:0xe05)+shadow]==1);
            } else assert(ram[0x922]==0x10 && ram[0xe06+shadow]==0x22);
            if (scenario==1) {
                /* The caller RTS returns to the live IRQ epilogue. */
                ram[0x1f3]=source.jp?0x4e:0x51; ram[0x1f4]=0x43;
                ram[0x1f5]=0x6b; ram[0x1f6]=0x81; ram[0x1f7]=0x12;
                ram[0x1f8]=0x34; ram[0x1f9]=0x56; ram[0x1fa]=0x20;
                ram[0x1fb]=0x78; ram[0x1fc]=0x56;
                ram[0x1f3]^=1;
                assert(!theron_v1_native_game_direction_continue_irq_return(&o));
                ram[0x1f3]^=1;
                uint8_t m=host.bus.mpr[2]; host.bus.mpr[2]^=1;
                assert(!theron_v1_native_game_direction_continue_irq_return(&o));
                host.bus.mpr[2]=m;
                assert(theron_v1_native_game_direction_continue_irq_return(&o));
                assert(!theron_v1_native_game_direction_continue_irq_return(&o));
                uint64_t ticks=line.master.elapsed_master;
                r=THERON_GAME_DIRECTION_STEP;
                for (unsigned i=0;r==THERON_GAME_DIRECTION_STEP;i++) {
                    assert(i<10); r=theron_v1_native_game_direction_step(&o,10000);
                }
                assert(r==THERON_GAME_DIRECTION_IRQ_RETURN &&
                    host.cpu.pc==(source.jp?0x434f:0x4352) && host.cpu.sp==0xf4);
                assert(line.master.elapsed_master==ticks+21u);
                TheronV1NativeGameIrqReturn irq={0};
                assert(theron_v1_native_game_irq_return_begin(&irq,&irq_source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
                TheronV1NativeGameIrqReturnResult ir=THERON_GAME_IRQ_RETURN_STEP;
                for (unsigned i=0;ir==THERON_GAME_IRQ_RETURN_STEP;i++) {
                    assert(i<20); ir=theron_v1_native_game_irq_return_step(&irq,10000);
                }
                assert(ir==THERON_GAME_IRQ_RETURN_DONE && host.cpu.pc==0x5678 && host.cpu.sp==0xfc);
                assert(host.cpu.x==0x12 && host.cpu.y==0x34 && host.cpu.a==0x56);
            }
        }
    }
    assert(host.bus.mpr[4]==0x40 && host.bus.mpr[5]==0x41);
    assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,4,saved4));
    assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,saved5));
    /* Reject a changed original caller byte before execution. */
    {
        unsigned offset=2u*8192u+((source.jp?0x4747u:0x474du)&8191u);
        ram[0x1f1]=source.jp?0x1f:0x25; ram[0x1f2]=0x47;
        host.cpu=(TheronV1ColdCpu){(uint16_t)(0xd26bu+delta),0,0,0,0x04,0xf0};
        cd[offset]^=1u;
        TheronV1NativeGameDirection bad={0};
        assert(!theron_v1_native_game_direction_begin(&bad,&source,&host,&bridge,THERON_CPU_CLOCK_HIGH));
        cd[offset]^=1u;
    }
    /* The source-qualified handoffs are deliberately constructed.
     * They verify instruction effects, not cold gameplay reachability. */
    {
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={.timed=&timed,.bound=true,
            .sample=command_sample,.direction_source=source,.direction_enabled=true,
            .previous_p=4};
        uint16_t vector=0;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6d));
        host.cpu=(TheronV1ColdCpu){0xd395,3,7,9,4,0xf0};
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xd3b0 && host.cpu.sp==0xee && ram[0x1ef]==0x97 &&
            ram[0x1f0]==0xd3 && line.master.elapsed_master==before+21u);
        host.cpu.pc=0xd3cb;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xcd87 && host.cpu.sp==0xee &&
            line.master.elapsed_master==before+33u);
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==(source.jp?0x453a:0x4540) && host.cpu.sp==0xec &&
            ram[0x1ed]==0x89 && ram[0x1ee]==0xcd &&
            line.master.elapsed_master==before+54u);
        /* $87 is SMB0. It sets bit zero without changing the flags. */
        for (unsigned value=0x80;value<=0x81;value++) {
            host.cpu=(TheronV1ColdCpu){0xcd8b,3,7,9,4,0xee};
            ram[0x3d]=(uint8_t)value;
            unsigned cycles=0;
            assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&cycles));
            assert(host.cpu.pc==0xcd8d && host.cpu.p==4 && cycles==7 && ram[0x3d]==0x81);
        }
        /* The far trampoline is caller-owned. Test the returned store
         * independently with its actual source opcode. */
        host.cpu.pc=0xcd8d; host.cpu.a=3;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==0xcd8f && ram[0xbb]==3 &&
            line.master.elapsed_master==before+66u);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        host.cpu=(TheronV1ColdCpu){0xc1fc,3,7,9,4,0xf0};
        /* JP natural motion receipt observed 02/03 -> 01/03 with
         * staged bytes 01/03. Other CPU fields are test fixtures. */
        ram[0xb4]=1; ram[0xb5]=3; ram[0x40]=2; ram[0x41]=3;
        uint64_t commit_start=line.master.elapsed_master;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(game.scene_tii.active && host.cpu.pc==0xc1fc &&
            ram[0x40]==2 && line.master.elapsed_master==commit_start);
        for (unsigned j=0;j<10 && game.scene_tii.active;j++)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!game.scene_tii.active && line.master.elapsed_master==commit_start+87u);
        assert(host.cpu.pc==0xc203 && host.cpu.sp==0xf0 && host.cpu.a==3 &&
            host.cpu.x==7 && host.cpu.y==9 && host.cpu.p==4 &&
            ram[0x40]==1 && ram[0x41]==3 && ram[0x1f0]==9 &&
            ram[0x1ef]==3 && ram[0x1ee]==7 &&
            line.master.elapsed_master==before+153u);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
        assert(!theron_v1_native_game_command_owns(&host.bus,0xc1fc));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        uint8_t saved=cd[6u*8192u+0x1fcu];
        cd[6u*8192u+0x1fcu]^=1u;
        host.cpu.pc=0xc1fc;
        unsigned cycles=0;
        assert(!theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&cycles));
        cd[6u*8192u+0x1fcu]=saved;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6b));
    }
    /* The helper is entered with a constructed $CD87 caller frame. Its
     * source, self-modifying operands and TDD are read from the real bank. */
    {
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6d));
        host.cpu=(TheronV1ColdCpu){0xcd87,3,7,9,4,0xf0};
        unsigned n=0,cycles=0;
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==(source.jp?0x453a:0x4540) && n==7);
        ram[0xd6]=0;
        for (unsigned j=0;j<9;j++) ram[0xbb-j]=(uint8_t)(0x40u+j);
        for (unsigned steps=0;host.cpu.pc!=0xcd8b;steps++) {
            assert(steps<40);
            assert(theron_v1_native_game_command_helper_owns(&host.bus,host.cpu.pc,source.jp));
            assert(theron_v1_native_game_command_helper_step(&host.bus,&host.cpu,source.jp,&n));
            cycles+=n;
        }
        assert(host.cpu.sp==0xee && host.cpu.a==3 && host.cpu.x==7 && host.cpu.y==9);
        assert(ram[0xd4]==0x8a && ram[0xd5]==0xcd && ram[0xd6]==10);
        assert(ram[0x309]==9);
        for (unsigned j=0;j<9;j++) {
            assert(ram[0x308-j]==(uint8_t)(0x40u+j));
            assert(ram[0xbb-j]==(uint8_t)(0x40u+j));
        }
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==0xcd8d);
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==0xcd8f && ram[0xbb]==3 && cycles==183);
        /* Reject a changed immutable helper byte. */
        host.cpu=(TheronV1ColdCpu){source.jp?0x453a:0x4540,3,7,9,4,0xee};
        ram[0x1ef]=0x89; ram[0x1f0]=0xcd;
        cd[(source.jp?0x53au:0x540u)]^=1u;
        assert(!theron_v1_native_game_command_helper_step(&host.bus,&host.cpu,source.jp,&n));
        cd[(source.jp?0x53au:0x540u)]^=1u;
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        /* Cover the independent zero/nonzero and mode branches. */
        for (unsigned db=0;db<2;db++) for (unsigned fa=0;fa<2;fa++)
        for (unsigned ad=0;ad<3;ad++) {
            ram[0xdb]=(uint8_t)db; ram[0xdfb+(source.jp?-1:0)]=(uint8_t)fa;
            ram[0xa9]=0xff; ram[0xad]=ad==0?4:ad==1?0x0e:0;
            ram[0x3f]=0x55;
            host.cpu=(TheronV1ColdCpu){0xc203,0,0,0,4,0xf0};
            for (unsigned steps=0;host.cpu.pc!=0xc22e && host.cpu.pc!=0xc23f;steps++) {
                assert(steps<30);
                assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
            }
            assert(ram[0xb3]==2 && ram[0xa9]==(!db&&!fa?0:0xff));
            if (ad==1) {
                assert(host.cpu.pc==0xc22e);
                assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
                assert(host.cpu.pc==(source.jp?0x5332:0x5337) && host.cpu.sp==0xee);
            } else assert(host.cpu.pc==0xc23f && ram[0xb1]==0x55 &&
                          ram[0xb8]==0xe8 && ram[0xb9]==3);
        }
    }
    /* Source-qualified command loop. Caller frames are constructed here;
     * no cold execution or successful far callback is implied. */
    {
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6d));
        unsigned n=0;
        ram[0xda]=1;
        host.cpu=(TheronV1ColdCpu){0xcd8f,0x33,0x77,0x22,0x81,0xf0};
        for (unsigned j=0;j<6;j++)
            assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==0x45dd+(source.jp?0:6) && host.cpu.sp==0xed &&
            ram[0x1f0]==0 && ram[0x1ef]==0xcd && ram[0x1ee]==0x99);
        /* The wrapper consumes its inline descriptor and returns to PLX. */
        host.cpu.pc=0xcd9c; host.cpu.sp=0xef;
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.x==0 && host.cpu.sp==0xf0 && host.cpu.pc==0xcd9d && n==4);
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==0xcd90 && host.cpu.x==1);
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==0xcda0 && n==4);
        ram[0xbb]=3;
        for (unsigned j=0;j<8;j++)
            assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==(source.jp?0x4d71:0x4d70) &&
            ram[0xb8]==0 && host.cpu.x==2 && ram[0x1ef]==0xad && ram[0x1f0]==0xcd);
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        host.cpu=(TheronV1ColdCpu){source.jp?0x5332:0x5337,0,0,0,4,0xf0};
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==(source.jp?0x532c:0x5331) && n==8 &&
            ram[0x1f0]==0x53 && ram[0x1ef]==(source.jp?0x33:0x38));
        host.cpu=(TheronV1ColdCpu){0xc23f,0,0,0,4,0xf0};
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==(source.jp?0x50f1:0x50f6) && n==7 &&
            ram[0x1f0]==0xc2 && ram[0x1ef]==0x41);
    }

    /* Selected pose/status far calls execute the authentic writable trampoline.
     * The callee is controlled here; its RTS is checked separately. */
    for (unsigned status=0;status<2;status++) {
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        memset(ram,0,8192);
        ram[0]=0x68;
        uint16_t caller=status?(source.jp?0x5d62u:0x5d64u):0xc2d5u;
        uint16_t base=source.jp?0x45ddu:0x45e3u;
        uint16_t target=status?(source.jp?0xd121u:0xd12fu):
                               (source.jp?0xd8ecu:0xd8ffu);
        if (status) { ram[0x1f1]=0x14; ram[0x1f2]=0xc7; }
        host.cpu=(TheronV1ColdCpu){caller,0x53,0x21,0x76,0x04,0xf0};
        unsigned n=0;
        assert(theron_v1_native_game_command_step(&host.bus,&host.cpu,source.jp,&n));
        assert(host.cpu.pc==base && host.cpu.sp==0xee && n==7);
        TheronV1NativePoseFar far={0};
        assert(theron_v1_native_pose_far_begin(&host.bus,&host.cpu,source.jp,&far));
        const unsigned clocks[]={4,4,4,4,4,4,2,2,3,2,3,3,4,3,2,7,5,2,7,2,2,5,7,2,2,2,2,2,4,2,4,5,4,4,7};
        for (unsigned i=0;i<sizeof clocks/sizeof clocks[0];i++) {
            assert(theron_v1_native_pose_far_step(&host.bus,&host.cpu,source.jp,&far,&n));
            assert(n==clocks[i]);
        }
        assert(host.cpu.pc==target && host.cpu.sp==0xeb &&
            host.bus.mpr[6]==(status?0x6b:0x6a) &&
            ram[0x1ec]==(uint8_t)(base+0x44u) &&
            ram[0x1ed]==(uint8_t)((base+0x44u)>>8) &&
            ram[0x1ee]==0x6e && host.cpu.a==0x53 && host.cpu.y==0x76);
        /* Model only the target's RTS, using its actual stacked word. */
        host.cpu.sp+=2; host.cpu.pc=base+0x45u; host.cpu.a=0x9a;
        ram[0x1ee]^=1u;
        assert(!theron_v1_native_pose_far_step(&host.bus,&host.cpu,source.jp,&far,&n));
        assert(far.phase==2 && host.cpu.pc==base+0x45u);
        ram[0x1ee]^=1u;
        for (unsigned i=0;i<5;i++) {
            const unsigned rc[]={4,4,5,4,7};
            assert(theron_v1_native_pose_far_step(&host.bus,&host.cpu,source.jp,&far,&n));
            assert(n==rc[i]);
        }
        assert(!far.phase && host.cpu.pc==caller+5u && host.cpu.sp==0xf0 &&
            host.bus.mpr[6]==0x6e && host.cpu.a==0x9a);
        /* A corrupted wrapper must not begin a new invocation. */
        host.cpu.pc=base; host.cpu.sp=0xee;
        size_t off=(base&8191u);
        cd[off]^=1u;
        assert(!theron_v1_native_pose_far_begin(&host.bus,&host.cpu,source.jp,&far));
        cd[off]^=1u;
    }


    /* Compose the selected pose target against the original bank. The draw
     * callee is a controlled boundary; no visible rendering is asserted. */
    for (unsigned old=0;old<4;old++) for (unsigned next=0;next<4;next++)
    for (unsigned count=0;count<=4;count++) {
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,1,0xf8));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6a));
        memset(ram,0,8192);
        ram[0]=0x68; ram[0x3f]=(uint8_t)old; ram[0xda]=(uint8_t)count;
        ram[0x8a]=0x55;
        for (unsigned i=0;i<4;i++) {
            ram[(source.jp?0x947:0x948)+i]=(uint8_t)i;
            ram[(source.jp?0x943:0x944)+i]=(uint8_t)(3-i);
        }
        ram[0x1ec]=source.jp?0x21:0x27; ram[0x1ed]=0x46;
        ram[0x1ee]=0x6e; ram[0x1ef]=0xd9; ram[0x1f0]=0xc2;
        TheronV1NativePoseFar far={.caller=0xc2d5,.entry_sp=0xee,
            .saved_mpr6=0x6e,.phase=2};
        uint16_t base=source.jp?0xd8ecu:0xd8ffu;
        uint16_t draw=source.jp?0xdbfau:0xdc0du;
        host.cpu=(TheronV1ColdCpu){base,(uint8_t)next,0x81,0x44,0x04,0xeb};
        unsigned n=0,steps=0;
        while (host.cpu.pc!=draw) {
            assert(steps++<100);
            assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,source.jp,&far,&n));
        }
        assert(n==7 && host.cpu.sp==0xe9 && host.bus.mpr[6]==0x6a);
        assert(ram[0x3f]==next);
        if (old!=next) assert(ram[0x8a]==((next+4u-old)&3u));
        else assert(ram[0x8a]==0x55);
        for (unsigned i=0;i<4;i++) {
            unsigned delta=(next+4u-old)&3u;
            assert(ram[(source.jp?0x947:0x948)+i]==
                (old!=next && i<count ? (i+delta)&3u : i));
            assert(ram[(source.jp?0x943:0x944)+i]==
                (old!=next && i<count ? (3u-i+delta)&3u : 3u-i));
        }
        /* The draw's real return leaves the target's RTS and far frame. */
        host.cpu.sp+=2; host.cpu.pc=base+50u;
        assert(theron_v1_native_pose_target_step(&host.bus,&host.cpu,source.jp,&far,&n));
        assert(n==7 && host.cpu.pc==(source.jp?0x4622u:0x4628u) && host.cpu.sp==0xed);
        /* Source and stack mutations cannot enter the target. */
        host.cpu.pc=base; host.cpu.sp=0xeb;
        size_t off=2u*8192u+(base&8191u);
        cd[off]^=1u;
        assert(!theron_v1_native_pose_target_step(&host.bus,&host.cpu,source.jp,&far,&n));
        cd[off]^=1u; ram[0x1ee]^=1u;
        assert(!theron_v1_native_pose_target_step(&host.bus,&host.cpu,source.jp,&far,&n));
        ram[0x1ee]^=1u;
    }

    /* Public timed routing keeps wrapper ownership across the banked
     * target handoff. The target RTS is controlled. */
    for (unsigned status=0;status<7;status++) {
        display=(TheronV1VdcDisplayClock){0};
        line=(TheronV1HostLineClock){0}; bridge=(TheronV1HostAudioClockBridge){0};
        audio=(TheronV1AdpcmSchedule){0};
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&bridge,&line,&audio));
        TheronV1ColdStage2Timed timed={.host=&host,.audio=&bridge,.bound=true};
        TheronV1NativeGameTimed game={.timed=&timed,.bound=true,.sample=command_sample,
            .direction_source=source,.direction_enabled=true};
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,2,0x68));
        assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,6,0x6e));
        memset(ram,0,8192); ram[0]=0x68;
        if (status) { ram[0x1f1]=0x14; ram[0x1f2]=0xc7; }
        uint16_t caller=status==1?(source.jp?0x5d62u:0x5d64u):0xc2d5u;
        uint16_t base=source.jp?0x45ddu:0x45e3u;
        uint16_t target=status==1?(source.jp?0xd121u:0xd12fu):
                               (source.jp?0xd8ecu:0xd8ffu);
        host.cpu=(TheronV1ColdCpu){caller,0x53,0x21,0x76,0x04,0xf0};
        uint16_t vector=0;
        uint64_t before=line.master.elapsed_master;
        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(host.cpu.pc==base && game.pose_far.phase==1 &&
            line.master.elapsed_master==before+21u && !vector);
        for (unsigned i=0;host.cpu.pc!=target;i++) {
            assert(i<40);
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        }
        assert(game.pose_far.phase==2 && host.cpu.sp==0xeb &&
            host.bus.mpr[6]==(status==1?0x6b:0x6a));
        if (status!=1) {
            uint16_t draw=source.jp?0xdbfau:0xdc0du;
            for (unsigned i=0;host.cpu.pc!=draw;i++) {
                assert(i<100);
                assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                    &vector)==THERON_NATIVE_GAME_TIMED_STEP);
            }
            /* Exercise the cache-hit return, including the actual inline
             * trampoline and its register restore. */
            memset(ram+0x2ff,1,0x100);
            ram[source.jp?0xdb:0xf7]=status>=2?1:0;
            ram[source.jp?0xdf9:0xdfa]=1;
            ram[source.jp?0xdf6:0xdf7]=status==3?2:status==4?0x20:status==5?0x45:status==6?0x60:0x58;
            for (unsigned i=0;host.cpu.pc!=(source.jp?0x4578u:0x457eu);i++) {
                assert(i<80);
                if (status>=2 && host.cpu.pc==(uint16_t)(draw+24u)) {
                    assert(host.cpu.a==((status==4 || status==6)?0:1));
                    unsigned expected=host.cpu.a? (source.jp?0x5be4u:0x5be6u) : draw+49u;
                    uint8_t src0=ram[source.jp?0xdf4:0xdf5],src1=ram[source.jp?0xdf5:0xdf6];
                    for (unsigned j=0;host.cpu.pc!=expected;j++) {
                        assert(j<20);
                        int ret=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                        assert(ret==THERON_NATIVE_GAME_TIMED_STEP || ret==THERON_NATIVE_GAME_TIMED_FRAME);
                    }
                    if (host.cpu.a) {
                        assert(ram[0x36]==src0 && ram[0x37]==src1 && host.cpu.sp==0xe5);
                        assert(ram[0x1e6]==(uint8_t)(draw+35u) && ram[0x1e7]==(uint8_t)((draw+35u)>>8));
                    }
                    if (host.cpu.a) {
                        assert(theron_v1_startup_5be4_pose_owns(&host.bus,&host.cpu,source.jp));
                        ram[0x1e6]^=1u;
                        assert(!theron_v1_startup_5be4_pose_owns(&host.bus,&host.cpu,source.jp));
                        ram[0x1e6]^=1u;
                        for (unsigned j=0;host.cpu.pc!=(source.jp?0x53efu:0x53f1u);j++) {
                            assert(j<20);
                            int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                            assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                        }
                        assert(host.cpu.sp==0xe1);
                        expected=source.jp?0x53ef:0x53f1;
                        /* The decode's first JSR enters the authentic type leaf.
                         * The leaf returns before the decode tests type 7. */
                        assert(theron_v1_startup_5be4_pose_child_owns(&host.bus,&host.cpu,source.jp));
                        /* Alternate project caller retains the same outer frame. */
                        {
                            TheronV1ColdCpu saved=host.cpu, project=host.cpu;
                            uint16_t sub=source.jp?0x5bc6:0x5bc8;
                            uint8_t lo=ram[0x1e2],hi=ram[0x1e3];
                            ram[0x1e2]=(uint8_t)(sub+21u); ram[0x1e3]=(uint8_t)((sub+21u)>>8);
                            project.pc=source.jp?0x5434:0x5436;
                            uint8_t mpr=host.bus.mpr[3];
                            host.cpu=project;
                            uint16_t end=source.jp?0x543a:0x543c;
                            for (unsigned n=0;host.cpu.pc!=end;n++) {
                                assert(n<12);
                                uint64_t start=line.master.elapsed_master;
                                int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                assert((z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME)
                                    && line.master.elapsed_master>start);
                            }
                            assert(host.cpu.a==13 && host.cpu.sp==0xe1 && host.bus.mpr[3]==(uint8_t)(13u+ram[0]));
                            for (unsigned n=0;host.cpu.pc!=(source.jp?0x5bdcu:0x5bdeu);n++) {
                                assert(n<24);
                                uint64_t start=line.master.elapsed_master;
                                int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                assert((z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME)
                                    && line.master.elapsed_master>start);
                            }
                            assert(host.cpu.sp==0xe3);
                            /* The real project return resumes the lookup's
                             * LDY/indirect read/RTS and wrapper comparison. */
                            uint16_t draw_end=(source.jp?0xdbfau:0xdc0du)+36u;
                            uint16_t nested=source.jp?0x52bb:0x52c0;
                            for (unsigned n=0;host.cpu.pc!=draw_end && host.cpu.pc!=nested;n++) {
                                assert(n<20);
                                uint64_t start=line.master.elapsed_master;
                                int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                assert((z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME)
                                    && line.master.elapsed_master>start);
                            }
                            if(host.cpu.pc==draw_end) {
                                assert(host.cpu.sp==0xe7);
                                TheronV1ColdCpu probe=host.cpu;
                                uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
                                for(unsigned n=0;probe.pc!=draw_end+13u &&
                                    probe.pc!=(source.jp?0x5c73u:0x5c75u);n++) {
                                    unsigned cycles=0; assert(n<5);
                                    assert(theron_v1_native_pose_draw_step(&host.bus,&probe,source.jp,
                                        &game.pose_far,&cycles) && cycles>0);
                                }
                                if(probe.pc==(source.jp?0x5c73u:0x5c75u)) {
                                    uint8_t mpr5=host.bus.mpr[5];
                                    uint16_t endpoint=source.jp?0xb920u:0xb9a3u;
                                    for(unsigned n=0;probe.pc!=endpoint;n++) {
                                        unsigned cycles=0; assert(n<15);
                                        bool ok=theron_v1_native_pose_draw_step(&host.bus,&probe,source.jp,
                                            &game.pose_far,&cycles);
                                        assert(ok && cycles>0);
                                    }
                                    assert(probe.sp==0xe1 && host.bus.mpr[5]==(uint8_t)(8u+ram[0]));
                                    TheronV1NativeLoadedTia tii={0};
                                    assert(theron_v1_native_pose_draw_tii_begin(&tii,&host.bus,&probe,
                                        source.jp,&game.pose_far,3));
                                    assert(tii.src==0x20a7 && tii.dst==(source.jp?0x2f2c:0x2f09) &&
                                        tii.len==21 && tii.mode==3 && tii.left==51);
                                    probe.pc+=7;
                                    unsigned cycles=0;
                                    assert(theron_v1_native_pose_draw_step(&host.bus,&probe,source.jp,
                                        &game.pose_far,&cycles) && cycles==7 &&
                                        probe.pc==(source.jp?0x5981:0x5983) && probe.sp==0xdf);
                                    uint8_t oldlo=ram[1],oldhi=ram[2];
                                    for(unsigned n=0;probe.pc!=endpoint+10u;n++) {
                                        assert(n<24); cycles=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,&probe,source.jp,
                                            &game.pose_far,&cycles) && cycles>0);
                                    }
                                    for(unsigned n=0;probe.pc!=endpoint+10u+91u &&
                                        probe.pc!=endpoint+10u+28u;n++) {
                                        assert(n<40); cycles=0;
                                        bool ok=theron_v1_native_pose_draw_step(&host.bus,&probe,source.jp,
                                            &game.pose_far,&cycles);
                                        assert(ok && cycles>0);
                                    }
                                    assert(probe.sp==0xe1 && ram[3]==(uint8_t)(endpoint+10u) &&
                                        ram[4]==(uint8_t)((endpoint+10u)>>8) &&
                                        ram[0x1e2]==oldlo && ram[0x1e3]==oldhi);
                                    /* A nonempty rectangle returns to the relative BSR.
                                     * Exercise its real stack write independently of
                                     * the empty branch's clocked RAM transfer. */
                                    {
                                        TheronV1ColdCpu call=probe;
                                        call.pc=(uint16_t)(endpoint+10u+28u);
                                        unsigned n=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,&call,
                                            source.jp,&game.pose_far,&n) && n==8);
                                        assert(call.pc==(source.jp?0xb8dfu:0xb962u) &&
                                            call.sp==0xdfu);
                                        assert(ram[0x1e0]==(uint8_t)(endpoint+10u+29u) &&
                                            ram[0x1e1]==(uint8_t)((endpoint+10u+29u)>>8));
                                        call=probe; call.pc=(uint16_t)(endpoint+10u+91u);
                                        uint8_t expected[21];
                                        for(unsigned i=0;i<21;i++)
                                            expected[i]=ram[(source.jp?0x2f2cu:0x2f09u)-0x2000u+i];
                                        TheronV1NativeLoadedTia transfer={0};
                                        assert(theron_v1_native_pose_draw_tii_begin(&transfer,
                                            &host.bus,&call,source.jp,&game.pose_far,3));
                                        assert(transfer.mode==3 && transfer.len==21 &&
                                            transfer.dst==0x20a7 && transfer.left==51);
                                        for(unsigned i=0;;i++) {
                                            assert(i<100);
                                            TheronV1NativeTiaResult r=theron_v1_native_loaded_tia_step(
                                                &transfer,&host.bus,&call,&bridge,1000000);
                                            assert(r!=THERON_NATIVE_TIA_ERROR);
                                            if(r==THERON_NATIVE_TIA_DONE) break;
                                        }
                                        assert(!memcmp(ram+0xa7,expected,21));
                                        assert(call.pc==(source.jp?0xb98cu:0xba0fu) &&
                                            call.sp==0xe1);
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &call,source.jp,&game.pose_far,&n) && n==2 && call.a==6);
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &call,source.jp,&game.pose_far,&n) && n==4 &&
                                            call.pc==(source.jp?0x59a3u:0x59a5u));
                                        /* The inline exit restores the saved caller pointer
                                         * and returns through the live $5C73/$5C75 frame. */
                                        for(unsigned i=0;call.pc!=(source.jp?0x5c76u:0x5c78u);i++) {
                                            assert(i<16); n=0;
                                            bool ok=theron_v1_native_pose_draw_step(&host.bus,
                                                &call,source.jp,&game.pose_far,&n);
                                            if(!ok) fprintf(stderr,"inline pc=%04x sp=%02x p=%02x ram=%02x%02x %02x%02x\n",
                                                call.pc,call.sp,call.p,ram[2],ram[1],ram[4],ram[3]);
                                            assert(ok && n>0);
                                        }
                                        assert(call.sp==0xe5 && ram[1]==oldlo && ram[2]==oldhi &&
                                            ram[3]==(uint8_t)(source.jp?0x5ccbu:0x5ccdu) && ram[4]==0x5c);
                                        n=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &call,source.jp,&game.pose_far,&n) && n==7 &&
                                            call.pc==(source.jp?0x5be4u:0x5be6u) && call.sp==0xe3);
                                        n=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &call,source.jp,&game.pose_far,&n) && n==7 &&
                                            call.pc==(source.jp?0x5bc6u:0x5bc8u) && call.sp==0xe1);
                                        assert(ram[0x1e2]==(source.jp?0xe6:0xe8) &&
                                            ram[0x1e3]==0x5b);
                                        /* Reuse the lookup through the bitmap's second
                                         * caller, preserving the additional JSR word. */
                                        assert(theron_v1_startup_5be4_pose_owns(
                                            &host.bus,&call,source.jp));
                                        ram[0x36]=0; ram[0x37]=0;
                                        for(unsigned i=0;call.pc!=(source.jp?0x53efu:0x53f1u);i++) {
                                            assert(i<12); n=0;
                                            assert(theron_v1_startup_5be4_step(
                                                &host.bus,&call,&n,source.jp) && n>0);
                                        }
                                        assert(call.sp==0xdfu &&
                                            theron_v1_startup_5be4_pose_child_owns(
                                                &host.bus,&call,source.jp));
                                        for(unsigned i=0;call.pc!=(source.jp?0x5c79u:0x5c7bu);i++) {
                                            assert(i<160); n=0;
                                            bool child=theron_v1_startup_5be4_pose_child_owns(
                                                &host.bus,&call,source.jp);
                                            bool ok=child ? theron_v1_startup_5be4_pose_child_step(
                                                &host.bus,&call,&n,source.jp) :
                                                theron_v1_startup_5be4_step(
                                                &host.bus,&call,&n,source.jp);
                                            if(!ok) fprintf(stderr,"lookup pc=%04x sp=%02x child=%d\n",
                                                call.pc,call.sp,child);
                                            assert(ok && n>0);
                                        }
                                        assert(call.sp==0xe5u);
                                        /* Both comparison outcomes retain the
                                         * original pose frame. The equal path
                                         * pushes the real nested JSR return. */
                                        TheronV1ColdCpu branch=call;
                                        branch.a=0x40; n=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &branch,source.jp,&game.pose_far,&n) && n==2);
                                        assert(branch.p&2u);
                                        TheronV1ColdCpu unequal=branch;
                                        unequal.p&=(uint8_t)~2u; n=0;
                                        assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &unequal,source.jp,&game.pose_far,&n) && n==4 &&
                                            unequal.pc==(source.jp?0x5c8cu:0x5c8eu));
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &branch,source.jp,&game.pose_far,&n) && n==2);
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &branch,source.jp,&game.pose_far,&n) && n==7 &&
                                            branch.pc==(source.jp?0x52fcu:0x5301u) &&
                                            branch.sp==0xe3u);
                                        assert(ram[0x1e4]==(source.jp?0x7fu:0x81u) &&
                                            ram[0x1e5]==0x5c);
                                        branch.x=0x5a;
                                        for(unsigned i=0;branch.pc!=(source.jp?0x5142u:0x5147u);i++) {
                                            assert(i<6); n=0;
                                            assert(theron_v1_native_pose_draw_step(&host.bus,
                                                &branch,source.jp,&game.pose_far,&n) && n>0);
                                        }
                                        assert(branch.sp==0xddu && branch.a==3 &&
                                            ram[0x1de]==(source.jp?0xc9u:0xceu) &&
                                            ram[0x1df]==0x51 && ram[0x1e0]==0x5a &&
                                            ram[0x1e1]==3 && ram[0x1e2]==(source.jp?0u:5u) &&
                                            ram[0x1e3]==0x53);
                                        for(unsigned i=0;branch.pc!=(source.jp?0x514bu:0x5150u);i++) {
                                            assert(i<24); n=0;
                                            assert(theron_v1_native_pose_draw_step(&host.bus,
                                                &branch,source.jp,&game.pose_far,&n) && n>0);
                                        }
                                        assert(branch.sp==0xddu &&
                                            host.bus.mpr[3]==(uint8_t)(ram[0]+12u) &&
                                            branch.x==(uint8_t)((ram[0x37]&0x3cu)>>2) &&
                                            branch.a==0x0c);
                                        uint8_t saved_x=branch.x, table;
                                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                                            (uint16_t)((source.jp?0x69e3u:0x69b7u)+saved_x),&table));
                                        for(unsigned i=0;branch.pc!=(source.jp?0x59b9u:0x59bbu);i++) {
                                            assert(i<12); n=0;
                                            assert(theron_v1_native_pose_draw_step(&host.bus,
                                                &branch,source.jp,&game.pose_far,&n) && n>0);
                                        }
                                        assert(branch.sp==0xdau && ram[0xdd]==saved_x &&
                                            ram[0x16]==table && ram[0x17]==0 &&
                                            ram[0x14]==ram[0x36] && ram[0x15]==(ram[0x37]&3u));
                                        unsigned lhs=ram[0x16]|((unsigned)ram[0x17]<<8);
                                        unsigned rhs=ram[0x14]|((unsigned)ram[0x15]<<8);
                                        unsigned product=lhs*rhs;
                                        for(unsigned i=0;branch.pc!=(source.jp?0x5160u:0x5165u);i++) {
                                            assert(i<2000); n=0;
                                            bool ok=theron_v1_native_pose_draw_step(&host.bus,
                                                &branch,source.jp,&game.pose_far,&n);
                                            if(!ok) fprintf(stderr,"product pc=%04x sp=%02x p=%02x\n",
                                                branch.pc,branch.sp,branch.p);
                                            if(!ok) fprintf(stderr,"ptr=%02x%02x bank=%02x mpr3=%02x y=%02x stack=%02x%02x %02x%02x %02x%02x\n",
                                                ram[0x3b],ram[0x3a],ram[0x3c],host.bus.mpr[3],branch.y,
                                                ram[0x1e3],ram[0x1e2],ram[0x1e5],ram[0x1e4],ram[0x1e7],ram[0x1e6]);
                                            assert(ok && n>0);
                                        }
                                        assert(branch.sp==0xdcu &&
                                            ((ram[0x1a]|((unsigned)ram[0x1b]<<8)|
                                             ((unsigned)ram[0x1c]<<16)|((unsigned)ram[0x1d]<<24)))==product);
                                        uint8_t x=ram[0xdd], l,h,k;
                                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                                            (uint16_t)((source.jp?0x69f3u:0x69c7u)+x),&l));
                                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                                            (uint16_t)((source.jp?0x6a03u:0x69d7u)+x),&h));
                                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                                            (uint16_t)((source.jp?0x6a13u:0x69e7u)+x),&k));
                                        unsigned ptr=(l|((unsigned)h<<8))+
                                            (ram[0x1a]|((unsigned)ram[0x1b]<<8));
                                        for(unsigned i=0;branch.pc!=(source.jp?0x5c80u:0x5c82u);i++) {
                                            assert(i<80); n=0;
                                            bool ok=theron_v1_native_pose_draw_step(&host.bus,
                                                &branch,source.jp,&game.pose_far,&n);
                                            if(!ok) fprintf(stderr,"tail pc=%04x sp=%02x p=%02x\n",
                                                branch.pc,branch.sp,branch.p);
                                            if(!ok) fprintf(stderr,"ptr=%02x%02x bank=%02x mpr3=%02x y=%02x stack=%02x%02x %02x%02x %02x%02x\n",
                                                ram[0x3b],ram[0x3a],ram[0x3c],host.bus.mpr[3],branch.y,
                                                ram[0x1e3],ram[0x1e2],ram[0x1e5],ram[0x1e4],ram[0x1e7],ram[0x1e6]);
                                            assert(ok && n>0);
                                        }
                                        assert(branch.sp==0xe5u && ram[0x3a]==(uint8_t)ptr &&
                                            ram[0x3b]==(uint8_t)(ptr>>8) && ram[0x3c]==k &&
                                            host.bus.mpr[3]==(uint8_t)(ram[0]+k));
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &branch,source.jp,&game.pose_far,&n) && n==7 &&
                                            branch.pc==(source.jp?0x5d97u:0x5d99u) &&
                                            branch.sp==0xe3u);
                                        n=0; assert(theron_v1_native_pose_draw_step(&host.bus,
                                            &branch,source.jp,&game.pose_far,&n) && n==7 &&
                                            branch.pc==(source.jp?0x45ddu:0x45e3u) &&
                                            branch.sp==0xe1u);
                                        assert(ram[0x1e2]==(source.jp?0x99u:0x9bu) &&
                                            ram[0x1e3]==0x5d &&
                                            ram[0x1e4]==(source.jp?0x82u:0x84u) &&
                                            ram[0x1e5]==0x5c);
                                        /* Real timed nested gateway, $6E child and
                                         * restore. Controlled empty pointers
                                         * select the short authentic return. */
                                        host.cpu=branch;
                                        ram[0x36]=ram[0x37]=0xff;
                                        for(unsigned k=0;host.cpu.pc!=
                                            (source.jp?0x5d9cu:0x5d9eu);k++) {
                                            assert(k<100);
                                            uint64_t before=line.master.elapsed_master;
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if ((z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME) || line.master.elapsed_master==before)
                                                fprintf(stderr,"nested fail jp=%d k=%u pc=%04x sp=%02x mpr6=%02x phase=%u result=%d\n",source.jp,k,host.cpu.pc,host.cpu.sp,host.bus.mpr[6],game.pose_nested_far.phase,z);
                                            assert((z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME) &&
                                                line.master.elapsed_master>before);
                                        }
                                        assert(!game.pose_nested_far.phase &&
                                            host.bus.mpr[6]==0x6a && host.cpu.sp==0xe3);
                                        assert(theron_v1_native_game_timed_step(&game,
                                            THERON_CPU_CLOCK_HIGH,10000,&vector)==
                                            THERON_NATIVE_GAME_TIMED_STEP);
                                        assert(host.cpu.pc==(source.jp?0x5c83u:0x5c85u) &&
                                            host.cpu.sp==0xe5);
                                        uint16_t data=source.jp?0x5cb7u:0x5cb9u;
                                        uint8_t inline_expected[2]={ram[0x8a],ram[0x8b]},v;
                                        uint16_t render=source.jp?0x5e93u:0x5e60u;
                                        for(unsigned k=0;host.cpu.pc!=render;k++) {
                                            assert(k<15);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        for(unsigned k=0;k<2;k++) {
                                            assert(theron_v1_scene_cold_bus_read(&host.bus,data+k,&v));
                                            assert(v==inline_expected[k]);
                                        }
                                        assert(host.cpu.sp==0xe3 && host.cpu.a==12 &&
                                            host.cpu.x==0x80 && ram[7]==12 && ram[9]==0x80);
                                        uint16_t glyph=source.jp?0xa47du:0xa30au;
                                        for(unsigned k=0;host.cpu.pc!=glyph;k++) {
                                            assert(k<55);
                                            uint64_t before=line.master.elapsed_master;
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"renderer fail jp=%d k=%u pc=%04x sp=%02x mpr5=%02x z=%d\n",source.jp,k,host.cpu.pc,host.cpu.sp,host.bus.mpr[5],z);
                                            assert((z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME) &&
                                                line.master.elapsed_master>before);
                                        }
                                        assert(host.cpu.sp==0xdd && host.bus.mpr[5]==(uint8_t)(ram[0]+9u));
                                        uint8_t glyph_bytes[24];
                                        memcpy(glyph_bytes,ram+0x8e,24);
                                        unsigned corrupt=9u*8192u+(glyph&8191u);
                                        cd[corrupt]^=1u;
                                        TheronV1NativeLoadedTia probe={0};
                                        assert(!theron_v1_native_pose_draw_tii_begin(&probe,
                                            &host.bus,&host.cpu,source.jp,&game.pose_far,3));
                                        cd[corrupt]^=1u;
                                        uint64_t glyph_ticks=line.master.elapsed_master;
                                        for(unsigned k=0;host.cpu.pc!=glyph+7u;k++) {
                                            assert(k<1000);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"tii fail jp=%d k=%u pc=%04x sp=%02x z=%d\n",source.jp,k,host.cpu.pc,host.cpu.sp,z);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        assert(line.master.elapsed_master==glyph_ticks+(17u+6u*24u)*3u);
                                        assert(!memcmp(ram+(source.jp?0xf2c:0xf09),glyph_bytes,24));
                                        for(unsigned k=0;host.cpu.pc!=render+24u;k++) {
                                            assert(k<500);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"glyph fail jp=%d k=%u pc=%04x sp=%02x z=%d\n",source.jp,k,host.cpu.pc,host.cpu.sp,z);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        assert(host.cpu.sp==0xdf);
                                        uint16_t second=source.jp?0xa48cu:0xa319u;
                                        uint64_t return_ticks=line.master.elapsed_master;
                                        for(unsigned k=0;host.cpu.pc!=second;k++) {
                                            assert(k<8);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        assert(host.cpu.sp==0xdd);
                                        assert(line.master.elapsed_master==return_ticks+
                                            (source.jp?26u:7u)*3u);
                                        if(source.jp) assert(ram[0xa0]==0x10 &&
                                            (ram[0xa3]&1u) && ram[0x9f]==0x14);
                                        uint16_t raw=(uint16_t)(render+(source.jp?36u:26u));
                                        assert(ram[0x1de]==(uint8_t)raw &&
                                            ram[0x1df]==(uint8_t)(raw>>8));

                                        unsigned code_off=9u*8192u+(second&8191u);
                                        TheronV1ColdCpu probe_cpu=host.cpu;
                                        unsigned probe_cycles=0;
                                        cd[code_off]^=1u;
                                        assert(!theron_v1_native_pose_draw_step(&host.bus,
                                            &probe_cpu,source.jp,&game.pose_far,&probe_cycles));
                                        cd[code_off]^=1u;
                                        uint64_t first_ticks=line.master.elapsed_master;
                                        int first=theron_v1_native_game_timed_step(&game,
                                            THERON_CPU_CLOCK_HIGH,10000,&vector);
                                        assert(first==THERON_NATIVE_GAME_TIMED_STEP &&
                                            line.master.elapsed_master==first_ticks+
                                                (source.jp?7u:8u)*3u);
                                        if(!source.jp) assert(host.cpu.pc==0xa2feu &&
                                            host.cpu.sp==0xdbu && ram[0x1dc]==0x1a &&
                                            ram[0x1dd]==0xa3);
                                        uint16_t nested=source.jp?0xa120u:0xa110u;
                                        uint16_t direct=source.jp?0xa415u:0xa291u;
                                        uint16_t finished=(uint16_t)(render+(source.jp?37u:27u));
                                        for(unsigned k=0;host.cpu.pc!=nested &&
                                            host.cpu.pc!=direct && host.cpu.pc!=finished;k++) {
                                            assert(k<100);
                                            /* Exercise the nested address branch with controlled
                                             * RAM data; instruction bytes remain original. */
                                            if(host.cpu.pc==(source.jp?0xa496u:0xa31bu)) {
                                                ram[0x99]=0; ram[0x9a]=0x2b;
                                                ram[0xb00]=0x20; ram[0xb20]=2; ram[0xb21]=3;
                                                ram[7]=0;
                                            }
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"extra fail jp=%d k=%u pc=%04x sp=%02x z=%d\n",
                                                    source.jp,k,host.cpu.pc,host.cpu.sp,z);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        assert(host.cpu.pc==nested && host.cpu.sp==0xdau);
                                        uint16_t block=source.jp?0xa135u:0xa123u;
                                        for(unsigned k=0;host.cpu.pc!=block;k++) {
                                            assert(k<20 && host.cpu.pc!=direct);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        uint8_t a=ram[0x93], b=ram[0x94];
                                        uint64_t ticks=line.master.elapsed_master;
                                        uint16_t handoff=source.jp?0xa144u:0xa132u;
                                        for(unsigned k=0;host.cpu.pc!=handoff;k++) {
                                            assert(k<30);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"nested fail jp=%d k=%u pc=%04x sp=%02x z=%d\n",
                                                    source.jp,k,host.cpu.pc,host.cpu.sp,z);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            if(host.cpu.pc==block+7u) {
                                                assert(line.master.elapsed_master==ticks+29u*3u);
                                                assert(ram[0x95]==a && ram[0x96]==b);
                                            }
                                        }
                                        assert(host.cpu.sp==0xdau);
                                        if(source.jp) { host.cpu.x=0; ram[0xa3]|=1u; }
                                        uint16_t endpoint=source.jp?0xa190u:0x44f7u;
                                        for(unsigned k=0;host.cpu.pc!=endpoint;k++) {
                                            assert(k<40);
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                fprintf(stderr,"dispatch fail jp=%d k=%u pc=%04x sp=%02x z=%d\n",
                                                    source.jp,k,host.cpu.pc,host.cpu.sp,z);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                z==THERON_NATIVE_GAME_TIMED_FRAME);
                                        }
                                        assert(host.cpu.sp==(source.jp?0xdau:0xd8u));
                                        if(!source.jp) assert(ram[0x1d9]==0x55 && ram[0x1da]==0xa1);
                                        if(source.jp) {
                                            uint8_t lo,hi;
                                            assert(theron_v1_scene_cold_bus_read(&host.bus,0x411d,&lo));
                                            assert(theron_v1_scene_cold_bus_read(&host.bus,0x411e,&hi));
                                            uint64_t ticks=line.master.elapsed_master;
                                            for(unsigned k=0;host.cpu.pc!=0xa197u;k++) {
                                                assert(k<110);
                                                int z=theron_v1_native_game_timed_step(&game,
                                                    THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                    z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(line.master.elapsed_master==ticks+(17u+6u*32u)*3u);
                                            for(unsigned j=0;j<32;j++)
                                                assert(ram[0xf54+j]==(j&1u?hi:lo));
                                            assert(theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector)==
                                                THERON_NATIVE_GAME_TIMED_STEP);
                                            assert(host.cpu.pc==0xe060u && host.cpu.sp==0xd8u &&
                                                ram[0x1d9]==0x99 && ram[0x1da]==0xa1);
                                            assert(theron_v1_native_pose_jp_bios_frame(&host.bus,host.cpu.sp,0));
                                            ram[0x1d9]^=1u;
                                            assert(!theron_v1_native_pose_jp_bios_frame(&host.bus,host.cpu.sp,0));
                                            ram[0x1d9]^=1u;
                                            cd[9u*8192u+0x4a7u]^=1u;
                                            assert(!theron_v1_native_pose_jp_bios_frame(&host.bus,host.cpu.sp,0));
                                            cd[9u*8192u+0x4a7u]^=1u;
                                        } else {
                                            uint8_t old=host.bus.mpr[4], bank=ram[0];
                                            uint64_t ticks=line.master.elapsed_master;
                                            for(unsigned k=0;host.cpu.pc!=0xa156u;k++) {
                                                assert(k<12);
                                                int z=theron_v1_native_game_timed_step(&game,
                                                    THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                    z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(host.cpu.sp==0xdau && host.bus.mpr[4]==(uint8_t)(bank+12u));
                                            assert(line.master.elapsed_master==ticks+32u*3u);
                                            assert(old!=0);
                                        }
                                        if(source.jp) {
                                            uint64_t ticks=line.master.elapsed_master;
                                            int z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                   z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            assert(host.cpu.pc==0xf124u && host.cpu.sp==0xd8u);
                                            assert(line.master.elapsed_master==ticks+4u*3u);
                                            z=theron_v1_native_game_timed_step(&game,
                                                THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                   z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            assert(host.cpu.pc==0xf1e3u && host.cpu.sp==0xd6u);
                                            assert(ram[0x1d7]==0x26u && ram[0x1d8]==0xf1u);
                                            const char *cardpath=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
                                            if(cardpath) {
                                                FILE *f=fopen(cardpath,"rb"); assert(f);
                                                uint8_t *card=malloc(262656u); assert(card);
                                                assert(fread(card,1,262656u,f)==262656u); fclose(f);
                                                TheronV1JpFontAsset font={0};
                                                assert(theron_v1_jp_font_asset_bind(&font,card+512u+0x10000u,THERON_V1_JP_FONT_BYTES));
                                                assert(theron_v1_jp_font_asset_bind_small(&font,card+512u+0x30000u,THERON_V1_JP_SMALL_FONT_BYTES));
                                                host.bus.jp_font=&font;
                                                for(unsigned k=0;host.cpu.pc!=0xa19au;k++) {
                                                    assert(k<20000u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                        fprintf(stderr,"bios fail k=%u pc=%04x sp=%02x z=%d mpr=%02x,%02x,%02x,%02x\n",
                                                            k,host.cpu.pc,host.cpu.sp,z,host.bus.mpr[3],host.bus.mpr[4],host.bus.mpr[5],host.bus.mpr[6]);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                assert(host.cpu.sp==0xdau && host.bus.mpr[5]==0x71u && host.bus.mpr[6]==0x6au);
                                                uint64_t ticks=line.master.elapsed_master;
                                                for(unsigned k=0;host.cpu.pc!=0xa209u;k++) {
                                                    assert(k<20000u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                        fprintf(stderr,"jp normalize fail k=%u pc=%04x sp=%02x z=%d\n",k,host.cpu.pc,host.cpu.sp,z);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                assert(host.cpu.sp==0xdau && line.master.elapsed_master>ticks);
                                                uint64_t copy_ticks=line.master.elapsed_master;
                                                for(unsigned k=0;host.cpu.pc!=0xa357u;k++) {
                                                    assert(k<20000u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                        fprintf(stderr,"jp copy fail k=%u pc=%04x sp=%02x z=%d\n",k,host.cpu.pc,host.cpu.sp,z);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                assert(host.cpu.sp==0xd8u && ram[0x1d9]==0x38 && ram[0x1da]==0xa2 &&
                                                       line.master.elapsed_master>copy_ticks);
                                                uint64_t tile_ticks=line.master.elapsed_master;
                                                for(unsigned k=0;host.cpu.pc!=0xa37du;k++) {
                                                    assert(k<40u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                uint8_t lo=ram[0x93],hi=ram[0x94];
                                                for(unsigned k=0;host.cpu.pc!=0xa384u;k++) {
                                                    assert(k<20u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                assert(vdc->ports.registers[1]==(uint16_t)(lo|((unsigned)hi<<8)));
                                                assert(line.master.elapsed_master>tile_ticks && host.cpu.sp==0xd8u);
                                                uint64_t vdc_ticks=line.master.elapsed_master;
                                                for(unsigned k=0;host.cpu.pc!=0xa239u;k++) {
                                                    assert(k<3000u);
                                                    z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                    if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                        fprintf(stderr,"jp vdc fail k=%u pc=%04x sp=%02x z=%d\n",k,host.cpu.pc,host.cpu.sp,z);
                                                    assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                                }
                                                assert(host.cpu.sp==0xdau && line.master.elapsed_master>vdc_ticks);
                                                host.bus.jp_font=NULL; free(card);
                                            }
                                        } else {
                                            uint8_t orig[6];
                                            uint16_t ptr=(uint16_t)(ram[0x9b]|((unsigned)ram[0x9c]<<8));
                                            for(unsigned j=0;j<6;j++)
                                                assert(theron_v1_scene_cold_bus_read(&host.bus,ptr+j,&orig[j]));
                                            uint64_t ticks=line.master.elapsed_master;
                                            for(unsigned k=0;host.cpu.pc!=0xa172u;k++) {
                                                assert(k<500);
                                                int z=theron_v1_native_game_timed_step(&game,
                                                    THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                       z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            for(unsigned j=0;j<6;j++) {
                                                uint8_t v=0;
                                                for(unsigned bit=0;bit<8;bit++)
                                                    v|=((orig[j]>>bit)&1u)<<(7u-bit);
                                                assert(ram[0xf03+j]==v);
                                            }
                                            assert(line.master.elapsed_master>ticks);
                                            assert(host.cpu.sp==0xdau);
                                            for(unsigned k=0;host.cpu.pc!=0xa1d3u;k++) {
                                                assert(k<4);
                                                int z=theron_v1_native_game_timed_step(&game,
                                                    THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP ||
                                                       z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(host.cpu.sp==0xd8u && ram[0x1d9]==0x79u &&
                                                   ram[0x1da]==0xa1u);
                                            uint64_t setup_ticks=line.master.elapsed_master;
                                            for(unsigned k=0;host.cpu.pc!=0xa1f7u;k++) {
                                                assert(k<40u);
                                                int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                    fprintf(stderr,"us setup fail k=%u pc=%04x sp=%02x z=%d\n",k,host.cpu.pc,host.cpu.sp,z);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(host.cpu.sp==0xd8u && line.master.elapsed_master>setup_ticks);
                                            uint64_t select_ticks=line.master.elapsed_master;
                                            int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                            assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            assert(host.cpu.pc==0xa1f9u && host.cpu.sp==0xd8u &&
                                                   line.master.elapsed_master==select_ticks+12u);
                                            uint8_t lo=ram[0x93],hi=ram[0x94];
                                            for(unsigned k=0;host.cpu.pc!=0xa200u;k++) {
                                                assert(k<20u);
                                                z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(vdc->ports.registers[1]==(uint16_t)(lo|((unsigned)hi<<8)) &&
                                                   line.master.elapsed_master==select_ticks+(4u+31u)*3u);
                                            uint64_t vdc_ticks=line.master.elapsed_master;
                                            for(unsigned k=0;host.cpu.pc!=0xa17au;k++) {
                                                assert(k<3000u);
                                                z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                                                if(z!=THERON_NATIVE_GAME_TIMED_STEP && z!=THERON_NATIVE_GAME_TIMED_FRAME)
                                                    fprintf(stderr,"us vdc fail k=%u pc=%04x sp=%02x z=%d\n",k,host.cpu.pc,host.cpu.sp,z);
                                                assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                                            }
                                            assert(host.cpu.sp==0xdau && line.master.elapsed_master>vdc_ticks);
                                        }

















                                    }
                                    assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,5,mpr5));
                                }
                                memcpy(ram,saved_ram,sizeof saved_ram);
                            }
                            assert(theron_v1_scene_cold_bus_set_mpr(&host.bus,3,mpr));
                            ram[0x1e2]=lo; ram[0x1e3]=hi; host.cpu=saved;
                        }
                        ram[0x1e2]^=1u;
                        assert(!theron_v1_startup_5be4_pose_child_owns(&host.bus,&host.cpu,source.jp));
                        ram[0x1e2]^=1u;
                        uint16_t leaf=source.jp?0x510c:0x5111;
                        before=line.master.elapsed_master;
                        assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                            &vector)==THERON_NATIVE_GAME_TIMED_STEP);
                        assert(host.cpu.pc==leaf && host.cpu.sp==0xdf &&
                            line.master.elapsed_master==before+21u);
                        for (unsigned k=0;host.cpu.pc!=expected+3u;k++) {
                            assert(k<6);
                            int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                            assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                        }
                        assert(host.cpu.sp==0xe1);
                        for (unsigned k=0;host.cpu.pc!=expected+11u && host.cpu.pc!=(source.jp?0x5bd5u:0x5bd7u);k++) {
                            assert(k<5);
                            int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                            assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                        }
                        /* Zero type falls through the comparisons and returns
                         * to the lookup; other types stop at their JSR. */
                        for (unsigned k=0;host.cpu.pc!=0x5bd5u && host.cpu.pc!=0x5bd7u &&
                            host.cpu.pc!=expected+15u && host.cpu.pc!=expected+26u &&
                            host.cpu.pc!=expected+37u && host.cpu.pc!=expected+48u &&
                            host.cpu.pc!=expected+59u;k++) {
                            assert(k<24);
                            int z=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                            assert(z==THERON_NATIVE_GAME_TIMED_STEP || z==THERON_NATIVE_GAME_TIMED_FRAME);
                        }
                        goto draw_test_done;
                    }
                    before=line.master.elapsed_master;
                    assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                        &vector)==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
                    assert(line.master.elapsed_master==before);
                    goto draw_test_done;
                }
                before=line.master.elapsed_master;
                int r=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP && line.master.elapsed_master>before);
            }
            for (unsigned i=0;i<40 && host.cpu.pc!=(uint16_t)(target+0x32u);i++) {
                uint16_t second=source.jp?0x4578u:0x457eu;
                bool transfer=host.cpu.pc==second+27u;
                uint8_t expected[32],count=0,lo=0;
                if (transfer) {
                    assert(theron_v1_scene_cold_bus_read(&host.bus,second+28u,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,second+32u,&count));
                    assert(count && count<=32u);
                    for (unsigned j=0;j<count;j++)
                        assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(0x2300u+lo-j),&expected[j]));
                }
                int rr=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                if (transfer) for (unsigned j=0;j<count;j++) {
                    uint8_t v;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(0x20bbu-j),&v));
                    assert(v==expected[j]);
                }
                assert(rr==THERON_NATIVE_GAME_TIMED_STEP || rr==THERON_NATIVE_GAME_TIMED_FRAME);
            }
            assert(host.cpu.pc==target+0x32u);
            host.cpu.a=0x9a;
            for (unsigned i=0;host.cpu.pc==target+0x32u;i++) {
                assert(i<10);
                int ret=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,&vector);
                assert(ret==THERON_NATIVE_GAME_TIMED_STEP || ret==THERON_NATIVE_GAME_TIMED_FRAME);
            }
            assert(host.cpu.pc==(source.jp?0x4622u:0x4628u));
        } else {
            before=line.master.elapsed_master;
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
            assert(line.master.elapsed_master==before && host.cpu.pc==target);
            host.cpu.sp+=2; host.cpu.pc=base+0x45u; host.cpu.a=0x9a;
        }
        for (unsigned i=0;i<5;i++)
            assert(theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,10000,
                &vector)==THERON_NATIVE_GAME_TIMED_STEP);
        assert(!game.pose_far.phase && host.cpu.pc==caller+5u &&
            host.cpu.sp==0xf0 && host.bus.mpr[6]==0x6e && host.cpu.a==0x9a);
    }

draw_test_done:
    free(vdc); free(cd); free(ram);
}
int main(void)
{
    const char *paths[]={getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),getenv("FIRESTAFF_THERON_TRACK02_JP_ISO"),
        getenv("FIRESTAFF_THERON_TRACK02_RAW"),getenv("FIRESTAFF_THERON_TRACK02_US_ISO")};
    const char *ids[]={THERON_TRACK02_MD5_JP_BIN,THERON_TRACK02_MD5_JP_ISO,
        THERON_TRACK02_MD5_US_BIN,THERON_TRACK02_MD5_US_ISO};
    unsigned n=0;
    for (unsigned i=0;i<4;i++) if (paths[i]) { check(paths[i],ids[i]); ++n; }
    if (!n) return 77;
    puts("PASS: live direction and dispatch match authenticated projections"); return 0;
}
