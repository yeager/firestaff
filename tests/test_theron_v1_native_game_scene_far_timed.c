#include "theron_v1_scene_a097.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_vdc_device.h"
#include "../src/theron/theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool scan(void *c,TheronV1HostScanEvent e,unsigned line,int f)
{ (void)c; (void)e; (void)line; (void)f; return true; }
static TheronV1ColdCpu *irq_probe;
static uint16_t irq_probe_helper,irq_probe_return;
static bool saw_cli_delay,saw_unmasked;
static bool irq(void *c,uint8_t p,TheronV1CpuIrqSample *s)
{
    (void)c; *s=(TheronV1CpuIrqSample){p,0,0};
    if (irq_probe && irq_probe->pc==irq_probe_helper+6u) {
        assert((p&4u) && !(irq_probe->p&4u));
        saw_cli_delay=true; *s=(TheronV1CpuIrqSample){p,4,4};
    } else if (irq_probe && irq_probe->pc==irq_probe_return) {
        assert(!(p&4u) && !(irq_probe->p&4u));
        saw_unmasked=true; *s=(TheronV1CpuIrqSample){p,4,4};
    }
    return true;
}
static unsigned vdc_reads,vdc_writes;
static bool vdc_read(void *ctx,uint32_t a,uint8_t *v)
{
    bool ok=a>=0x1fe002u && a<=0x1fe003u &&
        theron_v1_vdc_device_read_vrr(ctx,a&3u,v);
    if(ok) ++vdc_reads;
    return ok;
}
static bool vdc_write(void *ctx,uint32_t a,uint8_t v)
{
    if (a<0x1fe000u || a>0x1fe003u) return false;
    (void)theron_v1_vdc_device_write(ctx,a&3u,v,NULL);
    ++vdc_writes;
    return true;
}
static void block(TheronV1SceneColdMappedBus *b,uint16_t a,const uint8_t *p,size_t n)
{
    for (size_t i=0;i<n;i++)
        assert(theron_v1_scene_cold_bus_write(b,(uint16_t)(a+i),p[i]));
}
static void run(const char *path,const char *md5,unsigned mode)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)len); assert(track);
    assert(fread(track,1,(size_t)len,f)==(size_t)len); fclose(f);
    TheronV1NativeSceneFarCallSource far;
    TheronV1NativeSceneClipEntrySource clip;
    TheronV1NativeSceneFlagMapSource flag;
    TheronV1NativeSceneClipMapperSource mapper;
    TheronV1NativeSceneClipDescriptorSource descriptor;
    TheronV1NativeSceneClipBoundsSource bounds;
    TheronV1NativeSceneDrawPrefixSource draw;
    TheronV1NativeSceneClipFinishSource finish;
    TheronV1NativeSceneBitmapSetupSource bitmap;
    TheronV1NativeSceneTileEntrySource tile;
    TheronV1NativeSceneTilePlanesSource planes;
    TheronV1NativeSceneTileAddressSource address;
    TheronV1NativeSceneVdcKernelSource kernel;
    TheronV1NativeSceneTileCursorSource cursor;
    TheronV1NativeSceneRowCallSource row_call;
    TheronV1NativeSceneRowResumeSource row_resume;
    TheronV1NativeSceneSubentrySource subentry;
    TheronV1NativeSceneSubbodySource subbody;
    TheronV1NativeSceneSubwrapSource subwrap;
    TheronV1NativeSceneCameraSource camera;
    TheronV1NativeSceneTileHelperSource tile_helper;
    TheronV1NativeSceneReferenceSource reference;
    TheronV1SceneA097Source prelude;
    assert(theron_v1_native_scene_far_call_read(track,(size_t)len,md5,&far));
    assert(theron_v1_native_scene_clip_entry_read(track,(size_t)len,md5,&clip));
    assert(theron_v1_native_scene_flag_map_read(track,(size_t)len,md5,&flag));
    assert(theron_v1_native_scene_clip_mapper_read(track,(size_t)len,md5,&mapper));
    assert(theron_v1_native_scene_clip_descriptor_read(track,(size_t)len,md5,&descriptor));
    assert(theron_v1_native_scene_clip_bounds_read(track,(size_t)len,md5,&bounds));
    assert(theron_v1_native_scene_draw_prefix_read(track,(size_t)len,md5,&draw));
    assert(theron_v1_native_scene_clip_finish_read(track,(size_t)len,md5,&finish));
    assert(theron_v1_scene_a097_read(track,(size_t)len,md5,&prelude));
    assert(theron_v1_native_scene_bitmap_setup_read(track,(size_t)len,md5,&bitmap));
    assert(theron_v1_native_scene_tile_entry_read(track,(size_t)len,md5,&tile));
    assert(theron_v1_native_scene_tile_planes_read(track,(size_t)len,md5,&planes));
    assert(theron_v1_native_scene_tile_address_read(track,(size_t)len,md5,&address));
    assert(theron_v1_native_scene_vdc_kernel_read(track,(size_t)len,md5,&kernel));
    assert(theron_v1_native_scene_tile_cursor_read(track,(size_t)len,md5,&cursor));
    assert(theron_v1_native_scene_row_call_read(track,(size_t)len,md5,&row_call));
    assert(theron_v1_native_scene_row_resume_read(track,(size_t)len,md5,&row_resume));
    assert(theron_v1_native_scene_subentry_read(track,(size_t)len,md5,&subentry));
    assert(theron_v1_native_scene_subbody_read(track,(size_t)len,md5,&subbody));
    assert(theron_v1_native_scene_subwrap_read(track,(size_t)len,md5,&subwrap));
    assert(theron_v1_native_scene_camera_read(track,(size_t)len,md5,&camera));
    assert(theron_v1_native_scene_tile_helper_read(track,(size_t)len,md5,&tile_helper));
    assert(theron_v1_native_scene_reference_read(track,(size_t)len,md5,&reference));
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
    assert(ram && cd && vdc);
    if (mode>=11) {
        size_t media_base=!strcmp(md5,"b7afb338ad31be1025b53f9aff12d73a") ? 0x81800u : 0x82000u;
        for (unsigned bank=0;bank<32;bank++)
            assert(scene_media_copy_user(track,(size_t)len,md5,media_base+8192u*bank,cd+8192u*bank,8192));
    }
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=8192,
        .cd_ram=cd,.cd_size=262144,.backup_ram=backup,.backup_size=2048};
    TheronV1SceneColdHost host={0};
    uint8_t initial[]={0xff,0xf8,0x80,0,0,0,0,0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,initial,false));
    host.bound=true; host.cpu=(TheronV1ColdCpu){.pc=0x4002,.sp=0xf0,.p=4};
    host.bus.storage.read_other=vdc_read;
    host.bus.storage.write_other=vdc_write;
    host.bus.storage.other_context=vdc;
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
    TheronV1NativeSceneClipMapperSource bad={0};
    assert(!theron_v1_native_game_timed_enable_scene_clip_chain(&game,&bad,&descriptor,&bounds,&draw,&finish));
    assert(theron_v1_native_game_timed_enable_scene_clip_chain(&game,&mapper,&descriptor,&bounds,&draw,&finish));
    TheronV1NativeSceneBitmapSetupSource bad_bitmap={0};
    assert(!theron_v1_native_game_timed_enable_scene_bitmap_chain(&game,&bad_bitmap,&tile));
    assert(theron_v1_native_game_timed_enable_scene_bitmap_chain(&game,&bitmap,&tile));
    TheronV1NativeSceneTilePlanesSource bad_planes={0};
    assert(!theron_v1_native_game_timed_enable_scene_tile_planes(&game,&bad_planes));
    assert(theron_v1_native_game_timed_enable_scene_tile_planes(&game,&planes));
    TheronV1NativeSceneTileAddressSource bad_address={0};
    assert(!theron_v1_native_game_timed_enable_scene_tile_render(&game,&bad_address,&kernel,&cursor));
    assert(theron_v1_native_game_timed_enable_scene_tile_render(&game,&address,&kernel,&cursor));
    if (mode>=3) assert(theron_v1_native_game_timed_enable_scene_row_call(&game,&row_call));
    TheronV1NativeSceneRowResumeSource bad_row={0};
    assert(!theron_v1_native_game_timed_enable_scene_row_resume(&game,&bad_row));
    if (mode>=4) assert(theron_v1_native_game_timed_enable_scene_row_resume(&game,&row_resume));
    if (mode==6 || mode>=8) assert(theron_v1_native_game_timed_enable_scene_far_sequence(&game));
    if (mode>=8) assert(theron_v1_native_game_timed_enable_scene_subentry(&game,&subentry));
    if (mode>=9) assert(theron_v1_native_game_timed_enable_scene_subwrap(&game,&subbody,&subwrap));
    if (mode>=10) {
        game.scene_camera=camera;
        assert(theron_v1_native_game_timed_enable_scene_subcalls(&game,&tile_helper));
    }
    if (mode>=11) {
        TheronV1NativeSceneReferenceSource bad_reference={0};
        assert(!theron_v1_native_game_timed_enable_scene_reference(&game,&bad_reference));
        assert(theron_v1_native_scene_tile_gate_read(track,(size_t)len,md5,&game.scene_gate));
        assert(theron_v1_native_scene_tile_lookup_read(track,(size_t)len,md5,&game.scene_lookup));
        assert(theron_v1_native_game_timed_enable_scene_reference(&game,&reference));
        if (mode>=13) assert(theron_v1_native_game_timed_enable_scene_scan_prefix(&game));
    }
    if (mode==30 || mode==31) {
        TheronV1NativeScenePreludeSource pre;
        TheronV1NativeSceneMainSource main;
        TheronV1NativeMainInitSource init;
        assert(theron_v1_native_scene_prelude_read(track,(size_t)len,md5,&pre));
        assert(theron_v1_native_scene_main_read(track,(size_t)len,md5,&main));
        assert(theron_v1_native_main_init_read(track,(size_t)len,md5,&init));
        assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&pre));
        assert(theron_v1_native_game_timed_enable_scene_main(&game,&main));
        assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
        host.bus.mpr[2]=0x68; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
        ram[0]=0x68; ram[0xe08u+(init.wrapper_pc==0x45ddu?0u:1u)]=0;
        ram[0xda]=1; ram[0xd6]=4; ram[0xbb]=0x5a;
        ram[0x9cbu+(init.wrapper_pc==0x45ddu?0u:1u)]=1; ram[0x977u+(init.wrapper_pc==0x45ddu?0u:1u)]=2;
        host.cpu=(TheronV1ColdCpu){.pc=0x4077,.sp=0xff,.p=4,.a=0x31};
        game.scene_main_active=true;
        unsigned setters=0;
        uint8_t index=0;
        bool entered=false,returned=false,mapper=false,mapper_return=false;
        TheronV1NativeGameTimedResult r=THERON_NATIVE_GAME_TIMED_STEP;
        uint16_t vector=0;
        for (unsigned i=0;i<1200;i++) {
            if (host.cpu.pc==init.wrapper_pc && game.scene_init.inner) break;
            if (host.cpu.pc==(init.wrapper_pc==0x45ddu?0x5de3u:0x5de5u)) mapper=true;
            if (host.cpu.pc==0xd63eu) mapper_return=true;
            if (host.cpu.pc==0xd621u) {
                entered=true; index=host.cpu.x; ram[0xba]=mode==30?0:1;
                ram[0xb6]=0x12; ram[0xb7]=0x34;
                ram[(init.wrapper_pc==0x45ddu?0x96fu:0x970u)+index]=0x80;
            }
            if (host.cpu.pc==(init.wrapper_pc==0x45ddu?0x5ba3u:0x5ba5u)) {
                ++setters;
                /* A damaged nested return must be rejected before the store. */
                uint16_t at=(uint16_t)(0x2100u|(uint8_t)(host.cpu.sp+1u));
                uint8_t saved;
                assert(theron_v1_scene_cold_bus_read(&host.bus,at,&saved));
                assert(theron_v1_scene_cold_bus_write(&host.bus,at,(uint8_t)(saved^1u)));
                TheronV1NativeMainInit state=game.scene_init;
                TheronV1ColdCpu cpu=host.cpu;
                unsigned cycles=0;
                assert(theron_v1_native_main_init_step(&init,&state,&host.bus,&cpu,&cycles)==THERON_MAIN_INIT_INVALID);
                assert(!cycles && cpu.pc==host.cpu.pc && cpu.sp==host.cpu.sp);
                assert(theron_v1_scene_cold_bus_write(&host.bus,at,saved));
            }
            if (host.cpu.pc==0xd630u) returned=true;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_MAIN_CALL);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            if (r==THERON_NATIVE_GAME_TIMED_MAIN_CALL) break;
        }
        assert(entered && returned && setters==(mode==30?1u:2u));
        assert(r==THERON_NATIVE_GAME_TIMED_STEP && host.bus.mpr[6]==0x6e);
        assert(mapper && mapper_return && ram[9]==0x6c);
        assert(host.cpu.pc==init.wrapper_pc && game.scene_init.inner);
        assert(ram[0xba]==(mode==30?0:1) && host.cpu.x==ram[0xbb]);
        bool jp=init.wrapper_pc==0x45ddu;
        assert(ram[(jp?0x977u:0x978u)+index]==0x12);
        assert(ram[(jp?0x97bu:0x97cu)+index]==0x34);
        assert(ram[(jp?0x96fu:0x970u)+index]==(mode==30?0x82:0xa2));
        uint8_t lo,hi;
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2100u|(uint8_t)(host.cpu.sp+1u),&lo));
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2100u|(uint8_t)(host.cpu.sp+2u),&hi));
        assert((uint16_t)(lo|((unsigned)hi<<8))==0xd644u);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene position: original branch and bit setter"); return;
    }
    if (mode>=32 && mode<=35) {
        TheronV1NativeScenePreludeSource pre;
        TheronV1NativeSceneMainSource main;
        TheronV1NativeMainInitSource init;
        assert(theron_v1_native_scene_prelude_read(track,(size_t)len,md5,&pre));
        assert(theron_v1_native_scene_main_read(track,(size_t)len,md5,&main));
        assert(theron_v1_native_main_init_read(track,(size_t)len,md5,&init));
        assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&pre));
        assert(theron_v1_native_game_timed_enable_scene_main(&game,&main));
        assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
        game.scene_chain_enabled=true; game.scene_setup_enabled=true; game.scene_flag_map=flag;
        assert(theron_v1_native_game_timed_enable_scene_far(&game,&far,&clip));
        assert(theron_v1_native_game_timed_enable_scene_clip_chain(&game,&mapper,&descriptor,&bounds,&draw,&finish));
        assert(theron_v1_native_game_timed_enable_scene_bitmap_chain(&game,&bitmap,&tile));
        assert(theron_v1_native_game_timed_enable_scene_tile_planes(&game,&planes));
        assert(theron_v1_native_game_timed_enable_scene_tile_render(&game,&address,&kernel,&cursor));
        assert(theron_v1_native_game_timed_enable_scene_row_call(&game,&row_call));
        assert(theron_v1_native_game_timed_enable_scene_row_resume(&game,&row_resume));
        assert(theron_v1_native_game_timed_enable_scene_far_sequence(&game));
        assert(theron_v1_native_game_timed_enable_scene_subentry(&game,&subentry));
        assert(theron_v1_native_game_timed_enable_scene_subwrap(&game,&subbody,&subwrap));
        host.bus.mpr[2]=0x68; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
        ram[0]=0x68; ram[0xe08u+(init.wrapper_pc==0x45ddu?0u:1u)]=0;
        ram[0xda]=1; ram[0xd6]=4; ram[0xbb]=0x5a;
        ram[0x9cbu+(init.wrapper_pc==0x45ddu?0u:1u)]=1; ram[0x977u+(init.wrapper_pc==0x45ddu?0u:1u)]=2;
        host.cpu=(TheronV1ColdCpu){.pc=0x4077,.sp=0xff,.p=4,.a=0x31};
        game.scene_main_active=true;
        bool target=false,copy=false,resumed=false,called=false,returned=false;
        TheronV1NativeGameTimedResult r=THERON_NATIVE_GAME_TIMED_STEP;
        uint16_t vector=0;
        for (unsigned i=0;i<50000;i++) {
            if (host.cpu.pc==0xc14au && host.bus.mpr[6]==0x69) target=true;
            if (target && host.cpu.pc==tile_helper.trampoline_pc+0x32u) copy=true;
            if (host.cpu.pc==0xc14eu && host.bus.mpr[6]==0x69) {
                resumed=true; host.cpu.a=(mode&1u)?0x64:0x05;
            }
            if (host.cpu.pc==0xc166u) ram[0xdb]=(mode&2u)?0:1;
            if (host.cpu.pc==0xc1dfu) called=true;
            if (called && (host.cpu.pc==0xc174u || host.cpu.pc==0xc17fu)) {
                returned=true; break;
            }
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else if (r!=THERON_NATIVE_GAME_TIMED_STEP) {
                fprintf(stderr,"dispatch r=%d pc=%04x sp=%02x sub=%u phase=%u m6=%02x\n",
                  r,host.cpu.pc,host.cpu.sp,game.scene_init_subphase,game.scene_phase,host.bus.mpr[6]);
                assert(0);
            }
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(target && copy && resumed && called && returned);
        assert(host.bus.mpr[6]==0x69 && game.scene_init_active && game.scene_init.inner);
        assert(host.cpu.pc==((mode&2u)?0xc17fu:0xc174u));
        assert(ram[0xba]==((mode&1u)?0x0f:0x15));
        bool display=false,decimal=false,display_return=false;
        bool glyph=false,tile=false,transfer=false,loop=false;
        bool jp=init.wrapper_pc==0x45ddu;
        bool display_empty=false,display_nonempty=false;
        for(unsigned j=0;j<4000;j++) {
            if(host.cpu.pc==0xd653u) {
                ram[0x8a]=mode==26?0:(mode&1u)?0x23:0x07;
                ram[0x8b]=mode==26?0:(mode&1u)?1:0;
            }
            if(host.cpu.pc==0xd115u) display_empty=true;
            if(host.cpu.pc==0xd123u) display_nonempty=true;
            if(host.cpu.pc==0xd0eau && host.bus.mpr[6]==0x6c) display=true;
            if(host.cpu.pc==(init.wrapper_pc==0x45ddu?0x5a74u:0x5a76u)) decimal=true;
            if(host.cpu.pc==0xd658u && host.bus.mpr[6]==0x6e) display_return=true;
            if(host.cpu.pc==(jp?0x5e3au:0x5e60u) && host.cpu.sp==0xf6u) {
                glyph=true;
                if(mode==35) {
                    ram[0x1f9]^=1u;
                    r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                    assert(r==THERON_NATIVE_GAME_TIMED_FAILED);
                    free(track); free(ram); free(cd); free(vdc);
                    puts("Timed native nested presentation: corrupt frame rejected"); return;
                }
            }
            if(host.cpu.pc==(jp?0xa47du:0xa30au)) tile=true;
            if(tile && host.cpu.pc==(jp?0xa484u:0xa311u)) {
                assert(!memcmp(ram+(jp?0xf2cu:0xf09u),ram+0x8eu,24));
                transfer=true;
            }
            if(host.cpu.pc==(jp?0xa421u:0xa2a4u)) loop=true;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if(r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else if(r==THERON_NATIVE_GAME_TIMED_MAIN_CALL) break;
            else if(r!=THERON_NATIVE_GAME_TIMED_STEP) {
                fprintf(stderr,"after dispatch r=%d pc=%04x sp=%02x sub=%u phase=%u m6=%02x inner=%u target=%04x j=%u\n",
                  r,host.cpu.pc,host.cpu.sp,game.scene_init_subphase,game.scene_phase,host.bus.mpr[6],game.scene_init.inner,game.scene_init.target,j);
                for(unsigned z=1;z<=16;z++) fprintf(stderr,"%02x ",ram[0x100u+(uint8_t)(host.cpu.sp+z)]);
                fputc(10,stderr); assert(0);
            }
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(r==THERON_NATIVE_GAME_TIMED_MAIN_CALL && host.bus.mpr[6]==0x6eu);
        assert(!game.scene_init.inner && game.scene_init.target==0xd5c7u);
        assert(display && display_return);
        if(mode==26) assert(display_empty && !display_nonempty && !decimal);
        else assert(display_nonempty && !display_empty && decimal);
        assert(glyph && tile && transfer && loop);
        assert(host.cpu.pc==0xa120u || host.cpu.pc==0xa110u ||
               host.cpu.pc==0xa415u || host.cpu.pc==0xa291u);
        assert(game.scene_init_subphase==11u);
        assert(host.cpu.sp==0xecu || host.cpu.sp==0xedu);
        assert(game.scene_main_resume_sp==(uint8_t)(host.cpu.sp+2u));
        assert(ram[0x01]==0x67 && ram[0x02]==0xd6);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native nested presentation: original glyph renderer handoff"); return;
    }
    if (mode>=26 && mode<=29) {
        TheronV1NativeScenePreludeSource pre;
        TheronV1NativeSceneMainSource main;
        TheronV1NativeMainInitSource init;
        assert(theron_v1_native_scene_prelude_read(track,(size_t)len,md5,&pre));
        assert(theron_v1_native_scene_main_read(track,(size_t)len,md5,&main));
        assert(theron_v1_native_main_init_read(track,(size_t)len,md5,&init));
        assert(theron_v1_native_game_timed_enable_scene_prelude(&game,&pre));
        assert(theron_v1_native_game_timed_enable_scene_main(&game,&main));
        assert(theron_v1_native_game_timed_enable_scene_init(&game,&init));
        host.bus.mpr[2]=0x68; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
        ram[0]=0x68; ram[0xe08u+(init.wrapper_pc==0x45ddu?0u:1u)]=0;
        ram[0xda]=mode==26?0u:1u; ram[0xd6]=mode==26?0u:4u; ram[0xbb]=0x5a;
        if (mode>=28) { ram[0x9cbu+(init.wrapper_pc==0x45ddu?0u:1u)]=1; ram[0x977u+(init.wrapper_pc==0x45ddu?0u:1u)]=mode==28?1u:2u; }
        host.cpu=(TheronV1ColdCpu){.pc=0x4077,.sp=0xff,.p=4,.a=0x31};
        game.scene_main_active=true;
        bool saw_target=false,saw_copy=false,saw_resume=false;
        TheronV1NativeGameTimedResult r=THERON_NATIVE_GAME_TIMED_STEP;
        uint16_t vector=0;
        for (unsigned i=0;i<1000;i++) {
            if (mode==29 && host.cpu.pc==0xd621u) break;
            if (host.cpu.pc==0xd5c7u) saw_target=true;
            if (host.cpu.pc==tile_helper.trampoline_pc+0x32u) saw_copy=true;
            if (host.cpu.pc==0xd5cbu) saw_resume=true;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_MAIN_CALL);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            if (r==THERON_NATIVE_GAME_TIMED_MAIN_CALL) break;
        }
        assert(saw_target && saw_copy && saw_resume &&
            (mode==29 ? r==THERON_NATIVE_GAME_TIMED_STEP : r==THERON_NATIVE_GAME_TIMED_MAIN_CALL));
        static const uint16_t endpoint[]={0xd69f,0xd69a,0xd420,0xd621};
        assert(host.cpu.pc==endpoint[mode-26] && host.bus.mpr[6]==0x6e);
        assert(ram[mode==26?0x305u:0x309u]==0x5a && ram[0xbb]==0);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene presentation target: real inline and branch"); return;
    }
    host.bus.mpr[2]=0x68; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
    block(&host.bus,0xa1d1,far.caller,sizeof far.caller);
    if (mode>=6) block(&host.bus,0xa1d8,far.following,(size_t)far.following_count*7u);
    if (mode>=8) {
        block(&host.bus,subentry.caller_pc,subentry.caller,sizeof subentry.caller);
        block(&host.bus,subentry.wrapper_pc,subentry.wrapper,sizeof subentry.wrapper);
        if (mode>=9) {
            block(&host.bus,(uint16_t)(subwrap.pc+12u),subwrap.code,sizeof subwrap.code);
            block(&host.bus,0xa01b,subbody.code,sizeof subbody.code);
            block(&host.bus,0xa052,&subbody.early_rts,1);
        }
        if (mode>=10) {
            block(&host.bus,camera.transform_pc,camera.transform,sizeof camera.transform);
            block(&host.bus,(uint16_t)(camera.transform_pc+26u),camera.directions,sizeof camera.directions);
            block(&host.bus,(uint16_t)(camera.transform_pc+34u),camera.adjacent,sizeof camera.adjacent);
            block(&host.bus,tile_helper.entry_pc,tile_helper.entry,sizeof tile_helper.entry);
            block(&host.bus,tile_helper.trampoline_pc,tile_helper.trampoline,sizeof tile_helper.trampoline);
        }
    }
    block(&host.bus,0xc1df,far.dispatch,sizeof far.dispatch);
    block(&host.bus,far.enter_pc,far.enter,sizeof far.enter);
    block(&host.bus,far.clear_pc,far.clear,sizeof far.clear);
    block(&host.bus,far.resume_pc,far.resume,sizeof far.resume);
    block(&host.bus,0xc200,clip.code,sizeof clip.code);
    static const uint8_t prefix[]={0xf3,0x1d,0x41,0x62,0x20,0x20,0x00,0x20,0x00,0xc2};
    block(&host.bus,0xc39e,prefix,sizeof prefix);
    block(&host.bus,0xc240,mapper.calls,sizeof mapper.calls);
    block(&host.bus,mapper.mapper_pc,mapper.mapper,sizeof mapper.mapper);
    block(&host.bus,0xc247,descriptor.code,sizeof descriptor.code);
    block(&host.bus,0xc3a8,bounds.bounds,sizeof bounds.bounds);
    block(&host.bus,0xc2bf,bounds.flip,sizeof bounds.flip);
    block(&host.bus,0xc2d2,finish.clip,sizeof finish.clip);
    block(&host.bus,0xc3f8,finish.continuation,sizeof finish.continuation);
    block(&host.bus,finish.multiply_pc,finish.multiply,sizeof finish.multiply);
    block(&host.bus,0x411d,prelude.fill_pair,sizeof prelude.fill_pair);
    block(&host.bus,0xc4ab,bitmap.setup,sizeof bitmap.setup);
    block(&host.bus,0xc547,bitmap.skip,sizeof bitmap.skip);
    block(&host.bus,0xc515,bitmap.entry,sizeof bitmap.entry);
    block(&host.bus,0xc522,tile.call,sizeof tile.call);
    block(&host.bus,0xc618,tile.tile,sizeof tile.tile);
    block(&host.bus,0xc64d,planes.planes,sizeof planes.planes);
    block(&host.bus,0xc5e1,planes.helper,sizeof planes.helper);
    block(&host.bus,planes.map3_pc,planes.map3,sizeof planes.map3);
    block(&host.bus,planes.map5_pc,planes.map5,sizeof planes.map5);
    block(&host.bus,0xc6b2,address.code,sizeof address.code);
    block(&host.bus,0xc70d,kernel.kernel,sizeof kernel.kernel);
    block(&host.bus,0xc5a5,kernel.mask,sizeof kernel.mask);
    block(&host.bus,0xc71a,cursor.cursor,sizeof cursor.cursor);
    block(&host.bus,0xc612,cursor.empty,sizeof cursor.empty);
    block(&host.bus,0xca98,cursor.partial,sizeof cursor.partial);
    block(&host.bus,0xc525,row_call.loop,sizeof row_call.loop);
    block(&host.bus,row_call.trampoline_pc,row_call.trampoline,sizeof row_call.trampoline);
    size_t base=!strcmp(md5,"b7afb338ad31be1025b53f9aff12d73a") ? 0x81800u : 0x82000u;
    assert(scene_media_copy_user(track,(size_t)len,md5,base+5u*8192u,cd+5u*8192u,8192));
    assert(scene_media_copy_user(track,(size_t)len,md5,base+12u*8192u,cd+12u*8192u,8192));
    if (mode>=17) assert(scene_media_copy_user(track,(size_t)len,md5,base,cd,8192));
    if (mode>=21) memcpy(ram+0x1cd0,tile_helper.sprite_clear,sizeof tile_helper.sprite_clear);
    block(&host.bus,0xc52e,row_resume.code,sizeof row_resume.code);
    ram[0]=0x68; ram[1]=0x76; ram[2]=0x98;
    if (mode) { ram[0xa0]=0; ram[0xa1]=0x22; host.bus.mpr[3]=0x69; ram[0x200]=(mode>=2 ? 1 : 0); }
    /* Source $A1C7/$A1C9 sets the right edge before this call. */
    ram[0x71e]=0xdf; ram[0x71b]=0xff;
    host.cpu=(TheronV1ColdCpu){.pc=(mode && mode<6) ? 0xc1f1u : 0xa1d1u,.sp=0xf0,.p=4};
    game.scene_phase=11;
    uint64_t start=line.master.elapsed_master;
    TheronV1NativeGameTimedResult r=THERON_NATIVE_GAME_TIMED_STEP;
    uint64_t phases=0;
    bool bounds_return=false;
    unsigned row_returns=0;
    unsigned callers=0;
    uint16_t last_caller=0;
    bool type_fixture=false,open_fixture=false,builder_seen=false,pointer_fixture=false;
    bool reader_fixture=false,reader_seen=false; uint8_t reader_sp=0;
    bool reference_fixture=false,reference_seen=false; uint8_t reference_sp=0;
    bool bit_fixture=false,bit_seen=false; uint8_t bit_sp=0;
    bool split_fixture=false,split_seen=false; uint8_t split_sp=0;
    bool position_fixture=false,position_seen=false; uint8_t position_sp=0;
    bool sprite_fixture=false,sprite_seen=false; uint8_t sprite_sp=0;
    uint8_t builder_sp=0;
    bool far_test=mode>=41 && mode<=44, force_restore_end=mode==42;
    bool replay_test=mode==43, loop_test=mode==44;
    if(far_test) mode=40;
    if (mode==36 || mode==37 || mode==38 || mode==39 || mode==40) {
        host.bus.mpr[0]=0xff; host.bus.mpr[1]=0xf8; host.bus.mpr[2]=0x68;
        host.bus.mpr[3]=0x74; host.bus.mpr[4]=0x78; host.bus.mpr[5]=0x70;
        host.bus.mpr[6]=0x69; host.bus.mpr[7]=0;
        ram[0]=0x68; ram[1]=0x0e; ram[2]=0xa2; ram[0x47]=0;
        ram[0x710]=0x20; ram[0x716]=0x3f;
        static const uint8_t call[]={0x20,0x9f,0xb2};
        static const uint8_t outer[]={0,0,0x29,0x42,0x76,0x40};
        block(&host.bus,0xb025,call,sizeof call);
        block(&host.bus,0x21fa,outer,sizeof outer);
        host.cpu=(TheronV1ColdCpu){.pc=0xb025,.sp=0xf9,.p=3,.a=0,.x=3,.y=1};
        game.scene_phase=83; game.scene_prelude_call=false;
        bool seen84=false,seen12=false,seen86=false;
        uint16_t vector=0;
        for(unsigned i=0;i<1000000;i++) {
            if(game.scene_phase==84) seen84=true;
            if(game.scene_phase==12) seen12=true;
            if(game.scene_phase==86) { seen86=true; break; }
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if(r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else if(r!=THERON_NATIVE_GAME_TIMED_STEP) {
                fprintf(stderr,"B29F timed stopped result=%d phase=%u pc=%04x sp=%02x step=%u\n",
                  r,game.scene_phase,host.cpu.pc,host.cpu.sp,i); break;
            }
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        if(!seen86) fprintf(stderr,"B29F timed ended phase=%u pc=%04x sp=%02x seen84=%d 12=%d\n",
            game.scene_phase,host.cpu.pc,host.cpu.sp,seen84,seen12);
        assert(seen84 && seen12 && seen86 && host.cpu.pc==0xb2bb && host.cpu.sp==0xf7);
        r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        assert(r==THERON_NATIVE_GAME_TIMED_STEP && game.scene_phase==86 &&
            host.cpu.pc==0xb2bdu && host.cpu.a==ram[0x4e]);
        if(mode==39) {
            /* Follow the actual early clip return without replacing the
             * source stack or program counter. */
            ram[0x4f]=1;
            const uint16_t pcs[]={0xcdf9u,0xce0bu,0x5917u,0x5925u,0xce0eu,0x59a3u,0x59b6u};
            const uint8_t sps[]={0xf1u,0xf1u,0xefu,0xefu,0xf1u,0xf1u,0xf3u};
            unsigned seen=0;
            for(unsigned i=0;i<20000 && seen<7;i++) {
                if(seen<7 && host.cpu.pc==pcs[seen]) {
                    assert(host.cpu.sp==sps[seen] && host.bus.mpr[6]==0x69u);
                    if(seen==0) assert(game.scene_phase==101);
                    if(seen==2) assert(game.scene_phase==107);
                    if(seen==3) {
                        uint8_t x;
                        const uint16_t at[]={0x2727,0x2720,0x2721};
                        for(unsigned j=0;j<3;j++) {
                            assert(theron_v1_scene_cold_bus_read(&host.bus,at[j],&x));
                            assert(x==0);
                        }
                    }
                    ++seen;
                    if(seen==7) break;
                }
                r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"Live JP step %d at %04x, SP %02x, phase %u\n",
                        r,host.cpu.pc,host.cpu.sp,game.scene_phase);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(seen==7);
            uint8_t lo,hi;
            assert(theron_v1_scene_cold_bus_read(&host.bus,0x2003,&lo));
            assert(theron_v1_scene_cold_bus_read(&host.bus,0x2004,&hi));
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP && game.scene_phase==118 &&
                host.cpu.pc==(uint16_t)(lo|((unsigned)hi<<8)) &&
                host.cpu.pc==0xaec6 && host.cpu.sp==0xf3);
            for(unsigned i=0;i<20 && game.scene_phase==118;i++) {
                r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"JP resume %d at %04x SP %02x phase %u\n",
                        r,host.cpu.pc,host.cpu.sp,game.scene_phase);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(game.scene_phase==86 && host.cpu.pc==0xb2c9u && host.cpu.sp==0xf7u);
            for(unsigned i=0;i<2000 && game.scene_phase!=35 && game.scene_phase!=83 && game.scene_phase!=30;i++) {
                r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"JP return %d at %04x SP %02x phase %u\n",
                        r,host.cpu.pc,host.cpu.sp,game.scene_phase);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(game.scene_phase==30 && host.cpu.pc==0xa215u &&
                host.cpu.sp==0xfbu && !game.scene_prelude_call);
            for(unsigned i=0;i<2000 && game.scene_phase==30;i++) {
                r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(r!=THERON_NATIVE_GAME_TIMED_STEP)
                    fprintf(stderr,"JP subentry %d at %04x SP %02x phase %u\n",
                        r,host.cpu.pc,host.cpu.sp,game.scene_phase);
                assert(r==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(game.scene_phase==31);
            free(track); free(ram); free(cd); free(vdc);
            puts("Timed native JP clipped return PASS"); return;
        }
        if(mode==37 || mode==38 || mode==40) {
            /* Replay the live second draw with a nonzero $4F. */
            ram[0x4f]=1;
            uint8_t expected[5]={0}, dest[5]={0};
            bool plane=false, coordinate=false, palette=false, vdc_seen=false;
            bool restored=false,forced_restore=false;
            uint8_t expected_xlo=0,expected_xhi=0;
            unsigned reads_before=0,writes_before=0;
            uint8_t palette_expected[8]={0};
            uint8_t before[3]={0};
            bool called=false, saw_cly=false, entered_output=false;
            bool checked_prefix=false, checked_copy=false, changed=false, multiplied=false;
            bool first_tai=false, second_tai=false, checked_tii=false;
            unsigned expanded=0;
            for(unsigned i=0;i<20000;i++) {
                if(game.scene_phase==101 && host.cpu.pc==0xcdf9u && !entered_output) {
                    /* The captured path clips early. Seed the actual source
                     * return addresses to exercise the projection separately. */
                    assert(host.cpu.sp==0xf1u && host.cpu.a==0);
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x21ee,0x52));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x21ef,0xcf));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x21f0,0xf8));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x21f1,0xcd));
                    host.cpu.pc=0xc364; host.cpu.sp=0xed;
                    game.scene_phase=101; game.scene_prelude_call=false;
                    entered_output=true;
                }
                if(coordinate && ((mode==40 && ((far_test && restored && ((loop_test && game.scene_phase==121 && host.cpu.pc==0x45ddu) ||
                    (!loop_test && game.scene_phase==104 && host.cpu.pc==(replay_test?0xd06bu:0xd050u)) ||
                        (game.scene_phase==125 && host.cpu.pc==0xce08u))) ||
                    (!far_test && ((game.scene_phase==121 && host.cpu.pc==0x45ddu) ||
                    (game.scene_phase==35 && host.cpu.pc==0xd082u))))) ||
                    (mode!=40 && (host.cpu.pc==0xd60eu || host.cpu.pc==0xd62du ||
                    host.cpu.pc==0xd025u || host.cpu.pc==0xd02bu ||
                    host.cpu.pc==0xce0bu)))) { called=true; break; }
                if(game.scene_phase==102 && host.cpu.pc==0xcfe7u) ++expanded;
                if(game.scene_phase==117 && host.cpu.pc==0xc758u && !vdc_seen) {
                    vdc_seen=true; reads_before=vdc_reads; writes_before=vdc_writes;
                }
                if(game.scene_phase==116 && host.cpu.pc==0xc5a5u && !palette) {
                    uint8_t flag;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2027,&flag));
                    for(unsigned j=0;j<8;j++) {
                        uint8_t idx;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2082u+j,&idx));
                        if(flag&1u) assert(theron_v1_scene_cold_bus_read(&host.bus,0xa000u+idx,&palette_expected[j]));
                        else palette_expected[j]=idx;
                    }
                    palette=true;
                }
                if(game.scene_phase==114 && host.cpu.pc==0xd622u) {
                    if(mode==40) assert(theron_v1_scene_cold_bus_write(&host.bus,0x209d,1));
                    const uint16_t at[]={0x209b,0x2093,0x209d};
                    for(unsigned j=0;j<3;j++)
                        assert(theron_v1_scene_cold_bus_read(&host.bus,at[j],&before[j]));
                }
                if(game.scene_phase==114 && host.cpu.pc==0xd625u) {
                    const uint16_t at[]={0x209b,0x2093,0x209d};
                    for(unsigned j=0;j<3;j++) {
                        uint8_t v;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,at[j],&v));
                        assert(v==(uint8_t)(before[j]+(j==2?-1:1)));
                    }
                    coordinate=true;
                }
                if(game.scene_phase==113 && host.cpu.pc==0xd509u && !plane) {
                    uint8_t ix,sel,lo,hi,y,x,mask,extra;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x20a2,&ix));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x272cu+ix,&sel));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x20a0,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x20a1,&hi));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)((lo|((unsigned)hi<<8))+sel),&x));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2efcu+x,&y));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2093,&x));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x208a,&mask));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x208b,&extra));
                    const uint16_t tables[]={0xdbaa,0xd7af,0xd8ad,0xd9ac,0xdaab};
                    const uint8_t bases[]={0x82,0x62,0x6a,0x72,0x7a};
                    for(unsigned j=0;j<5;j++) {
                        uint8_t v;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,tables[j]+y,&v));
                        uint8_t prior; dest[j]=(uint8_t)(bases[j]+x);
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2000u|dest[j],&prior));
                        expected[j]=(v&0x03u)|prior;
                    }
                    plane=true;
                }
                if(game.scene_phase==101 && host.cpu.pc==0xce02u && !game.scene_tii.active) {
                    for(unsigned j=0;j<4;j++) {
                        uint8_t src,dst;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2090+j,&src));
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x2897+j,&dst));
                        assert(src==dst);
                    }
                    checked_prefix=true;
                }
                if(game.scene_phase==106 && host.cpu.pc==0xd072u && !checked_tii) {
                    for(unsigned j=0;j<2;j++) {
                        uint8_t src,dst;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x20a0u+j,&src));
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x20beu+j,&dst));
                        assert(src==dst);
                    }
                    checked_tii=true;
                }
                if(game.scene_phase==106 && !game.scene_tii.active &&
                    (host.cpu.pc==0xd07bu || host.cpu.pc==0xd082u)) {
                    bool second=host.cpu.pc==0xd082u;
                    for(unsigned j=0;j<(second?32u:8u);j++) {
                        uint8_t src,dst;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                            (second?0x411du:0xd119u)+(j&1u),&src));
                        assert(theron_v1_scene_cold_bus_read(&host.bus,
                            (second?0x2062u:0x2082u)+j,&dst));
                        assert(src==dst);
                    }
                    if(second) second_tai=true; else first_tai=true;
                }
                if(game.scene_phase==104 && host.cpu.pc==0xd021u && !checked_copy) {
                    uint8_t lo,hi;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0xd01b,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0xd01c,&hi));
                    for(unsigned j=0;j<0x71;j++) {
                        uint8_t src,dst;
                        assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)((lo|((unsigned)hi<<8))+j),&src));
                        assert(theron_v1_scene_cold_bus_read(&host.bus,0x272c+j,&dst));
                        assert(src==dst);
                    }
                    checked_copy=true;
                }
                if(game.scene_phase==104 && host.cpu.pc==0xd02fu && !changed && mode==38) {
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x272c,1));
                    changed=true;
                }
                if(game.scene_phase==105) multiplied=true;
                bool cly=host.cpu.pc==0xc2a4u;
                uint8_t prior_x=host.cpu.x, prior_p=host.cpu.p;
                if(cly) host.cpu.y=0x7fu;
                if(far_test && game.scene_phase==122 && host.cpu.pc==0xd0f9u) {
                    uint8_t lo,hi,dx,dy;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x21ed,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x21ee,&hi));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2094,&dx));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2095,&dy));
                    unsigned sum=(unsigned)lo+dx;
                    expected_xlo=(uint8_t)sum;
                    expected_xhi=(uint8_t)(hi+dy+(sum>>8));
                    restored=true;
                }
                if(loop_test && restored && game.scene_phase==104 && host.cpu.pc==0xd050u) {
                    uint8_t lo,hi;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2021,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2022,&hi));
                    assert(lo==expected_xlo && hi==expected_xhi);
                }
                if(force_restore_end && game.scene_phase==122 && host.cpu.pc==0xd10au) {
                    uint8_t v;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x209e,&v));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x208e,v));
                    forced_restore=true;
                }
                if(far_test && game.scene_phase==121 && host.cpu.pc==0x45ddu) {
                    uint8_t opcode; unsigned cycles=0;
                    TheronV1ColdCpu before_cpu=host.cpu;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x45dd,&opcode));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x45dd,(uint8_t)(opcode^1u)));
                    assert(theron_v1_native_scene_row_call_step(&game.scene_row_call,
                        &host.bus,&host.cpu,&cycles)==THERON_NATIVE_ROW_CALL_INVALID);
                    assert(!memcmp(&before_cpu,&host.cpu,sizeof before_cpu));
                    assert(theron_v1_scene_cold_bus_write(&host.bus,0x45dd,opcode));
                }
                r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(cly) {
                    assert(host.cpu.pc==0xc2a5u && host.cpu.y==0 &&
                        host.cpu.x==prior_x && host.cpu.p==prior_p);
                    saw_cly=true;
                }
                if(far_test && r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host.cpu.pc==0xce08u && restored) { called=true; break; }
                if(r!=THERON_NATIVE_GAME_TIMED_STEP) {
                    fprintf(stderr,"render stopped r=%d phase=%u pc=%04x sp=%02x p=%02x a=%02x x=%02x y=%02x i=%u\n",
                     r,game.scene_phase,host.cpu.pc,host.cpu.sp,host.cpu.p,host.cpu.a,host.cpu.x,host.cpu.y,i);
                    break;
                }
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(saw_cly && entered_output && called && host.cpu.sp==(host.cpu.pc==0x45ddu?0xeau:host.cpu.pc==0xd06bu?0xecu:host.cpu.pc==0xd050u?0xeeu:host.cpu.pc==0xce08u?0xf0u:0xecu) &&
                (mode==40?(host.cpu.pc==0x45ddu || host.cpu.pc==0xd082u || (far_test && (host.cpu.pc==0xd050u || host.cpu.pc==0xd06bu || host.cpu.pc==0xce08u))):
                    (host.cpu.pc==0xd60eu || host.cpu.pc==0xd62du)) &&
                host.bus.mpr[6]==0x69u);
            if(mode==40) {
                assert(palette && vdc_seen);
                assert(vdc_reads-reads_before==(loop_test?64u:32u));
                if(far_test) {
                    uint8_t xlo,xhi;
                    assert(restored && forced_restore==force_restore_end);
                    assert(host.cpu.pc==(force_restore_end?0xce08u:loop_test?0x45ddu:replay_test?0xd06bu:0xd050u));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2021,&xlo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2022,&xhi));
                    if(!loop_test) assert(xlo==expected_xlo && xhi==expected_xhi);
                    assert(vdc_writes-writes_before>32);
                    uint8_t lo,hi;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x4620,&lo));
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x4621,&hi));
                    assert(lo==0x57 && hi==0xd6 && host.bus.mpr[6]==0x69);
                } else assert(vdc_writes-writes_before==32);
                for(unsigned j=0;j<8;j++) {
                    uint8_t v;
                    assert(theron_v1_scene_cold_bus_read(&host.bus,0x2082u+j,&v));
                    if(!loop_test) assert(v==palette_expected[j]);
                }
                uint8_t bank;
                assert(theron_v1_scene_cold_bus_read(&host.bus,0x2027,&bank));
                assert(host.bus.mpr[5]==((bank&1u)?0x71u:0x69u));
            }
            assert(first_tai && second_tai && checked_tii);
            assert(plane);
            for(unsigned j=0;!loop_test && j<5;j++) {
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(&host.bus,0x2000u|dest[j],&v));
                assert(v==expected[j]);
            }
            assert(expanded==256 && checked_prefix && checked_copy &&
                changed==(mode==38) && multiplied==(mode==38));
            for(unsigned row=0;row<16;row++) for(unsigned col=0;col<16;col++) {
                uint8_t high,low,out;
                assert(theron_v1_scene_cold_bus_read(&host.bus,0xcf70u+row,&high));
                assert(theron_v1_scene_cold_bus_read(&host.bus,0xcf70u+col,&low));
                assert(theron_v1_scene_cold_bus_read(&host.bus,0x2efcu+row*16u+col,&out));
                assert(out==(uint8_t)((high<<4)|low));
            }
            free(track); free(ram); free(cd); free(vdc);
            puts("Timed native JP renderer prefix PASS"); return;
        }
        /* Both source-selected $ADB1 calls take the zero return when
         * $4E/$4F are clear. Keep the authentic B027 outer frame live. */
        assert(ram[0x4e]==0 && ram[0x4f]==0);
        unsigned draws=0,returns=0;
        bool at_return=false;
        for(unsigned i=0;i<1000;i++) {
            if(game.scene_phase==87 && host.cpu.pc==0xadb1u) ++draws;
            if(game.scene_phase==86 && (host.cpu.pc==0xb2c2u || host.cpu.pc==0xb2c9u))
                ++returns;
            if(game.scene_phase==88 && host.cpu.pc==0xb028u) { at_return=true; break; }
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            assert(r==THERON_NATIVE_GAME_TIMED_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(at_return && draws==2 && returns==2 && host.cpu.sp==0xf9u);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native JP B29F clip continuation PASS"); return;
    }
    if (mode==23 || mode==24 || mode==25) {
        /* Resume the last inline call with its saved far pointer and
         * the real JSR $A097 caller frame still on the stack. */
        assert(scene_media_copy_user(track,(size_t)len,md5,base+8u*8192u,cd+8u*8192u,8192));
        uint16_t last=(uint16_t)(subentry.caller_pc+13u*9u+2u);
        uint16_t raw=far.enter_pc==0x5981u ? 0x4229u : 0x422cu;
        ram[1]=(uint8_t)last; ram[2]=(uint8_t)(last>>8); ram[3]=7; ram[4]=0;
        ram[0x1ef]=0x76; ram[0x1f0]=0x98;
        ram[0x1f1]=(uint8_t)raw; ram[0x1f2]=(uint8_t)(raw>>8);
        ram[0x1f3]=0x76; ram[0x1f4]=0x40;
        host.cpu=(TheronV1ColdCpu){.pc=far.resume_pc,.sp=0xee,.p=4,.a=7};
        game.scene_phase=11;
        ram[5]=0xff; ram[6]=0x7f;
        ram[0x7a0]=0x5a; ram[0x926]=0x81;
        ram[0x0dfe]=mode==25 ? 1u : 0u; ram[0x0dff]=mode==25 ? 1u : 0u;
        if (mode==24) {
            irq_probe=&host.cpu;
            irq_probe_helper=far.enter_pc==0x5981u ? 0x43c5u : 0x43c8u;
            irq_probe_return=(uint16_t)(raw+4u);
            saw_cli_delay=saw_unmasked=false;
        }
        uint16_t vector=0;
        for (unsigned i=0;i<1000 && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL &&
            r!=THERON_NATIVE_GAME_TIMED_IRQ_OTHER;i++) {
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_SCENE_CALL ||
                r==THERON_NATIVE_GAME_TIMED_IRQ_OTHER);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        if (mode==24) assert(r==THERON_NATIVE_GAME_TIMED_IRQ_OTHER && vector==0xfffau &&
            saw_cli_delay && saw_unmasked);
        else assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
        irq_probe=NULL;
        assert(host.cpu.pc==(mode==24 ? (uint16_t)(raw+4u) : 0x4077u) &&
            ram[5]==0 && ram[6]==0x80 &&
            host.cpu.sp==(mode==24 ? 0xf2u : 0xf4u) && !(host.cpu.p&4u) && game.scene_phase==(mode==24 ? 30u : 0u) &&
            ram[0x71f]==0 && ram[0x71d]==0 && ram[0x71e]==0xdf &&
            ram[0x79d]==0xff && ram[0x79e]==0xff);
        if (mode!=24) {
            assert(ram[0x926]==0xdb && ram[0x7a0]==0 &&
                ram[far.enter_pc==0x5981u ? 0xdfeu : 0xdffu]==0);
            if (mode==25) assert(ram[0xd0]==0x28 && ram[0xcf]==0xbc &&
                ram[0xd1]==0 && ram[0xd2]==0 && ram[0xd3]==0x10 && host.cpu.a==0x10);
            else assert(host.cpu.a==0 && (host.cpu.p&2u));
        }
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene cleanup: real caller and far return"); return;
    }
    for (unsigned i=0;i<1000000 && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
        if (mode>=21 && game.scene_phase==42 && !sprite_fixture) {
            host.cpu.pc=tile_helper.entry_pc==0x5527u ? 0x5670u : 0x5672u;
            host.cpu.a=mode==21 ? 0xffu : 1u; host.cpu.x=0; host.cpu.y=3;
            sprite_sp=host.cpu.sp; sprite_fixture=true;
        }
        if (mode>=21 && game.scene_phase==61) sprite_seen=true;
        if (mode==21 && sprite_seen && game.scene_phase==42 &&
            host.cpu.pc==(tile_helper.entry_pc==0x5527u ? 0x5673u : 0x5675u)) break;
        if (mode==20 && game.scene_phase==42 && !position_fixture) {
            /* Exercise the authenticated position routine with an explicit
             * JSR frame and region-specific operands. */
            unsigned offset=game.scene_tile_helper.position_pc==0x4785u ? 0u : 1u;
            uint16_t raw=(uint16_t)(game.scene_tile_helper.family_pc-1u);
            position_sp=host.cpu.sp;
            assert(theron_v1_scene_cold_bus_write(&host.bus,0x2100u|host.cpu.sp,(uint8_t)(raw>>8)));
            --host.cpu.sp;
            assert(theron_v1_scene_cold_bus_write(&host.bus,0x2100u|host.cpu.sp,(uint8_t)raw));
            --host.cpu.sp;
            host.cpu.pc=game.scene_tile_helper.position_pc;
            host.cpu.a=0x81; host.cpu.x=0x5a; host.cpu.y=0xff;
            ram[0x934+offset]=0x81; ram[0x935+offset]=0x82; ram[0x936+offset]=0x12;
            game.scene_phase=60; position_fixture=true;
        }
        if (mode==20 && game.scene_phase==60) position_seen=true;
        if (mode==20 && position_seen && game.scene_phase==42 &&
            host.cpu.pc==game.scene_tile_helper.family_pc) break;
        if (mode==19 && game.scene_phase==42 && !split_fixture) {
            host.cpu.pc=tile_helper.entry_pc==0x5527u ? 0x5601u : 0x55fcu;
            ram[0x36]=0; ram[0x37]=0; split_sp=host.cpu.sp; split_fixture=true;
        }
        if (mode==19 && game.scene_phase==59) split_seen=true;
        if (mode==19 && split_seen && game.scene_phase==42 &&
            host.cpu.pc==(tile_helper.entry_pc==0x5527u ? 0x5604u : 0x55ffu)) break;
        if (mode==18 && game.scene_phase==42 && !bit_fixture) {
            host.cpu.pc=tile_helper.entry_pc==0x5527u ? 0x55e3u : 0x55e5u;
            ram[0x3a]=0; ram[0x3b]=0x22; ram[0x202]=0x75;
            bit_sp=host.cpu.sp; bit_fixture=true;
        }
        if (mode==18 && game.scene_phase==58) bit_seen=true;
        if (mode==18 && bit_seen && game.scene_phase==42 &&
            host.cpu.pc==(tile_helper.entry_pc==0x5527u ? 0x55e6u : 0x55e8u)) break;
        if (mode==17 && game.scene_phase==42 && !reference_fixture) {
            host.cpu.pc=tile_helper.entry_pc==0x5527u ? 0x56dbu : 0x56ddu;
            host.cpu.x=host.cpu.y=0; reference_sp=host.cpu.sp; reference_fixture=true;
        }
        if (mode==17 && game.scene_phase==36) reference_seen=true;
        if (mode==17 && reference_seen && game.scene_phase==42 &&
            host.cpu.pc==(tile_helper.entry_pc==0x5527u ? 0x56deu : 0x56e0u)) break;
        /* Exercise the source reader call site with authenticated table data. */
        if (mode==16 && game.scene_phase==42 && !reader_fixture) {
            host.cpu.pc=tile_helper.reader_pc==0x51a2u ? 0x55f5u : 0x55f7u;
            ram[0x36]=0; ram[0x37]=0; reader_sp=host.cpu.sp; reader_fixture=true;
        }
        if (mode==16 && game.scene_phase==56) reader_seen=true;
        if (mode==16 && reader_seen && game.scene_phase==42 &&
            host.cpu.pc==(tile_helper.reader_pc==0x51a2u ? 0x55f8u : 0x55fau)) break;
        /* Exercise the US source call site after the kernel path. Its live
         * table data selects a different branch in this bounded fixture. */
        if (mode==15 && tile_helper.pointer_pc==0x517eu && game.scene_phase==42 &&
            (phases&(UINT64_C(1)<<51)) && !pointer_fixture) {
            host.cpu.pc=0x560au; ram[0x36]=0; ram[0x37]=0; pointer_fixture=true;
        }
        if (mode==15 && game.scene_phase==55 && host.cpu.pc==tile_helper.builder_pc && !builder_seen) {
            builder_seen=true; builder_sp=host.cpu.sp;
        }
        if (mode==15 && builder_seen && game.scene_phase==54 &&
            host.cpu.pc==tile_helper.pointer_pc+14u) break;
        if (mode==14 && game.scene_phase==42 && !type_fixture) {
            /* Exercise the in-bounds ground scan as a separate fixture. */
            host.cpu.pc=(uint16_t)(tile_helper.entry_pc+0x166u);
            ram[0x36]=0; ram[0x37]=0; type_fixture=true;
        }
        if (mode>=15 && game.scene_phase==45 && !open_fixture) {
            /* Exercise a nonzero open-scan bit before its nested call. */
            ram[0xb8]=1; open_fixture=true;
        }
        if (mode>=9 && game.scene_phase==31 && host.cpu.pc==0xa01b) {
            ram[0x704]=ram[0x707]=ram[0x70d]=(mode>=10 ? 1 : 0);
        }
        if (mode==9 && game.scene_phase==11 && host.cpu.pc==far.resume_pc &&
            (phases & (UINT64_C(1)<<32))) break;
        if (mode>=6 && game.scene_phase==11 &&
            theron_v1_native_scene_far_call_is_caller(&far,host.cpu.pc) &&
            last_caller!=host.cpu.pc) {
            last_caller=host.cpu.pc;
            ++callers;

        }
        if (mode>=4 && mode<6 && game.scene_phase==11 && host.cpu.pc==0xc1f4u) break;
        if (mode>=4 && game.scene_phase==28 && host.cpu.pc==0xc52eu) {
            if (!row_returns) ram[0x8e]=(mode==5 ? 2 : 1);
            ++row_returns;
        }
        if (mode>=12 && game.scene_phase==36 && host.cpu.pc==reference.entry_pc) {
            /* Exercise the in-bounds nested lookup as a separate fixture. */
            host.cpu.x=host.cpu.y=0;
            ram[0x34]=0; ram[0x35]=0x60; ram[0x2a]=0; ram[0x2b]=0x60;
            ram[0x2c]=8; ram[0x2d]=45; ram[0x2e]=46;
        }
        if (mode>=12 && game.scene_phase==40 && host.cpu.pc==game.scene_gate.gate_pc)
            host.cpu.x=host.cpu.y=0;
        if (game.scene_phase) phases|=UINT64_C(1)<<game.scene_phase;
        if (game.scene_phase==16 && host.cpu.pc==0xc3f5u) bounds_return=true;
        uint16_t vector=0;
        r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(&bridge));
        else if (r!=THERON_NATIVE_GAME_TIMED_STEP && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL) {
            fprintf(stderr,"result %d pc %04x phase %u step %u zp=%02x%02x Y=%02x mpr=%02x,%02x,%02x,%02x\n",r,host.cpu.pc,game.scene_phase,i,ram[0xa1],ram[0xa0],host.cpu.y,host.bus.mpr[2],host.bus.mpr[3],host.bus.mpr[5],host.bus.mpr[6]); abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    if (mode==21 || mode==22) {
        assert(sprite_fixture && sprite_seen && ram[0xbb]==0 && ram[0xb9]==2);
        if (mode==21) assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            game.scene_phase==42 && host.cpu.sp==sprite_sp);
        else {
            assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && game.scene_phase==35 &&
                host.cpu.pc==(tile_helper.entry_pc==0x5527u ? 0x49b4u : 0x49bau) &&
                host.cpu.sp<sprite_sp && (phases&(UINT64_C(1)<<62)) &&
                (phases&(UINT64_C(1)<<63)));
            uint8_t lo,hi;
            assert(theron_v1_scene_cold_bus_read(&host.bus,
                (uint16_t)(0x2100u|(uint8_t)(host.cpu.sp+1u)),&lo));
            assert(theron_v1_scene_cold_bus_read(&host.bus,
                (uint16_t)(0x2100u|(uint8_t)(host.cpu.sp+2u)),&hi));
            assert((uint16_t)(lo|((unsigned)hi<<8))==(uint16_t)(row_call.trampoline_pc+0x44u));
        }
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native sprite clear: live RAM prefix and nested boundary"); return;
    }
    if (mode==20) {
        unsigned offset=game.scene_tile_helper.position_pc==0x4785u ? 0u : 1u;
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            position_fixture && position_seen && game.scene_phase==42 && host.cpu.sp==position_sp &&
            host.cpu.a==0x82 && ram[0x934+offset]==2 && ram[0x935+offset]==0x82 &&
            ram[0x936+offset]==0x13 && ram[0x937+offset]==0x5a);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene position: live coordinate carry and RTS"); return;
    }
    if (mode==19) {
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            split_fixture && split_seen && game.scene_phase==42 && host.cpu.sp==split_sp &&
            (phases&(UINT64_C(1)<<55)) && (phases&(UINT64_C(1)<<56)));
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene split: live nested builder and RTS"); return;
    }
    if (mode==18) {
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            bit_fixture && bit_seen && game.scene_phase==42 && host.cpu.sp==bit_sp &&
            host.cpu.a==1);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene bit: live indirect read and RTS"); return;
    }
    if (mode==17) {
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            reference_fixture && reference_seen && game.scene_phase==42 && host.cpu.sp==reference_sp);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene reference: live direct call and RTS"); return;
    }
    if (mode==16) {
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) &&
            reader_fixture && reader_seen && (phases&(UINT64_C(1)<<55)) &&
            game.scene_phase==42 && host.cpu.sp==reader_sp);
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene reader: live nested builder and RTS"); return;
    }
    if (mode==15) {
        const uint64_t required=(UINT64_C(1)<<44)|(UINT64_C(1)<<45)|(UINT64_C(1)<<46)|
            (UINT64_C(1)<<47)|(UINT64_C(1)<<48)|(UINT64_C(1)<<49)|(UINT64_C(1)<<50)|
            (UINT64_C(1)<<51)|(UINT64_C(1)<<54)|(UINT64_C(1)<<55);
        assert((r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_FRAME) && builder_seen && open_fixture &&
            (phases&required)==required && game.scene_phase==54 &&
            host.cpu.pc==tile_helper.pointer_pc+14u && host.cpu.sp==(uint8_t)(builder_sp+2u));
        free(track); free(ram); free(cd); free(vdc);
        puts("Timed native scene builder: live BSR and RTS"); return;
    }
    if (mode) {
        const unsigned draw_phases=(1u<<11)|(1u<<14)|(1u<<19)|(1u<<25);
        if (mode<6) assert(line.master.elapsed_master>start && (phases & draw_phases)==draw_phases);
        if (mode>=2 && mode<6) {
            const unsigned nonempty=(1u<<21)|(1u<<23)|(1u<<24);
            assert((phases & nonempty)==nonempty);
        } else if (mode<6) assert(!(phases & ((1u<<21)|(1u<<23)|(1u<<24))));
        if (mode>=10) {
            if (r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL || game.scene_phase!=35)
                fprintf(stderr,"subcalls result=%d phase=%u pc=%04x sp=%02x phases=%llx\n",
                    r,game.scene_phase,host.cpu.pc,host.cpu.sp,(unsigned long long)phases);
            assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && game.scene_phase==35);
            if (mode>=11) {
                unsigned off=(uint16_t)(host.cpu.pc-tile_helper.entry_pc);
                bool route=off==136u || off==138u || off==0x166u || off==0x1c6u || off==0x1deu;
                bool call=host.cpu.pc==0x44e7u || host.cpu.pc==0x44edu ||
                    host.cpu.pc==0x5764u || host.cpu.pc==0x5766u || host.cpu.pc==0x510cu ||
                    host.cpu.pc==0x5111u || host.cpu.pc==0x503bu || host.cpu.pc==0x5040u ||
                    host.cpu.pc==0x5142u || host.cpu.pc==0x5147u || host.cpu.pc==0x5179u ||
                    host.cpu.pc==0x517eu || host.cpu.pc==0x51a2u || host.cpu.pc==0x51a7u ||
                    host.cpu.pc==0x5192u || host.cpu.pc==0x5197u || host.cpu.pc==0x5803u ||
                    host.cpu.pc==0x5805u || host.cpu.pc==0x5764u || host.cpu.pc==0x5766u ||
                    host.cpu.pc==0x570du || host.cpu.pc==0x570fu || (host.cpu.pc==0xcff7u || host.cpu.pc==0xce0bu) ||
                    host.cpu.pc==0x5a76u || host.cpu.pc==0x51c5u || host.cpu.pc==0x51cau;
                bool scan_return=mode>=13 && (host.cpu.pc<tile_helper.entry_pc ||
                    host.cpu.pc>=tile_helper.entry_pc+sizeof tile_helper.entry);
                if (mode>=15) assert(host.cpu.pc<tile_helper.trampoline_pc ||
                    host.cpu.pc>=tile_helper.trampoline_pc+sizeof tile_helper.trampoline);
                assert(route || call || scan_return);
                if (mode==14) assert(type_fixture && (phases & (UINT64_C(1)<<43)));
                if (mode==15) assert(open_fixture && (phases & (UINT64_C(1)<<44)) &&
                    (phases & (UINT64_C(1)<<45)) && (phases & (UINT64_C(1)<<46)) &&
                    (phases & (UINT64_C(1)<<47)) && (phases & (UINT64_C(1)<<48)) &&
                    (phases & (UINT64_C(1)<<49)) && (phases & (UINT64_C(1)<<50)) &&
                    (phases & (UINT64_C(1)<<51)));
                if (mode==15 && tile_helper.trampoline_pc==0x453au)
                    assert((phases & (UINT64_C(1)<<52)) && (phases & (UINT64_C(1)<<53)) &&
                        (phases & (UINT64_C(1)<<54)) && (phases & (UINT64_C(1)<<55)) &&
                        host.cpu.pc==0xb025u);
                if (mode==15 && tile_helper.trampoline_pc==0x4540u)
                    assert(host.cpu.pc==0xb0a8u);
                if (mode>=13) assert(phases & (UINT64_C(1)<<42));
                assert((phases & (UINT64_C(1)<<36)) && (phases & (UINT64_C(1)<<37)) &&
                    (phases & (UINT64_C(1)<<40)));
                if (mode>=12) assert((phases & (UINT64_C(1)<<39)) &&
                    (phases & (UINT64_C(1)<<41)));
            } else assert(host.cpu.pc==tile_helper.next_pc);
            assert((phases & (UINT64_C(1)<<33)) && (phases & (UINT64_C(1)<<34)));
        } else if (mode==9) {
            assert(r==THERON_NATIVE_GAME_TIMED_STEP && game.scene_phase==11);
            assert(host.cpu.pc==far.resume_pc && (phases & (UINT64_C(1)<<32)));
        } else if (mode==8) {
            assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && game.scene_phase==31);
            assert(host.cpu.pc==0xa01b && host.cpu.sp==0xec);
            assert((phases & (1u<<30)) && line.master.elapsed_master>start);
        } else if (mode>=6) {
            assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
            unsigned expected=mode==6 ? (unsigned)far.following_count+1u : 1u;
            assert(callers==expected);
            assert(host.cpu.pc==(uint16_t)(0xa1d1u+7u*expected));
            assert(host.cpu.sp==0xf0u && host.bus.mpr[5]==0x70u);
            assert(line.master.elapsed_master>start);
            const unsigned clip_phases=(1u<<11)|(1u<<12)|(1u<<13)|(1u<<15)|(1u<<16);
            assert((phases & clip_phases)==clip_phases);
        } else if (mode>=4) {
            assert(r==THERON_NATIVE_GAME_TIMED_STEP);
            assert(game.scene_phase==11 && host.cpu.pc==0xc1f4u && host.cpu.sp==0xf0u);
            assert((phases & (1u<<26)) && (phases & (1u<<28)) && (phases & (1u<<29)));
            assert(row_returns==(mode==5 ? 2u : 1u));
        } else {
            assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && game.scene_prelude_call);
            if (mode==3) {
                assert(game.scene_phase==27 && host.cpu.pc==0xc52eu && host.cpu.sp==0xecu);
                assert((phases & (1u<<26)) && host.bus.mpr[6]==0x69 && ram[0xc4]==0);
            } else assert(game.scene_phase==26 && host.cpu.pc==0xc525u && host.cpu.sp==0xecu);
            assert(!theron_v1_native_game_timed_scene_far_resume(&game,host.cpu.p));
        }
        free(track); free(ram); free(cd); free(vdc);
        return;
    }
    assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && line.master.elapsed_master>start);
    const unsigned common_phases=(1u<<11)|(1u<<12)|(1u<<13)|(1u<<15)|(1u<<16);
    assert((phases & common_phases)==common_phases);
    /* With this explicitly initialized bus, the original regional inline
     * descriptor takes different bounds branches. US returns before draw;
     * JP exercises the complete draw-prefix/clip-finish path. */
    if (!strcmp(md5,"f23601102138f87c33025877767ebf76")) {
        assert(bounds_return && !(phases & ((1u<<17)|(1u<<18))));
    } else {
        const unsigned draw_phases=(1u<<17)|(1u<<18);
        assert(!bounds_return && (phases & draw_phases)==draw_phases);
    }
    if (host.cpu.pc==0xc515u) {
        assert(game.scene_phase==14);
        /* Model only the external draw owner's completed RTS contract. */
        uint8_t lo,hi;
        ++host.cpu.sp; assert(theron_v1_scene_cold_bus_read(&host.bus,0x2100u|host.cpu.sp,&lo));
        ++host.cpu.sp; assert(theron_v1_scene_cold_bus_read(&host.bus,0x2100u|host.cpu.sp,&hi));
        host.cpu.pc=(uint16_t)((lo|((unsigned)hi<<8))+1u);
        assert(host.cpu.pc==0xc1f4u);
        assert(theron_v1_native_game_timed_scene_far_resume(&game,host.cpu.p));
        r=THERON_NATIVE_GAME_TIMED_STEP;
        for (unsigned i=0;i<100 && r!=THERON_NATIVE_GAME_TIMED_SCENE_CALL;i++) {
            uint16_t vector=0;
            r=theron_v1_native_game_timed_step(&game,THERON_CPU_CLOCK_HIGH,8,&vector);
            if (r==THERON_NATIVE_GAME_TIMED_FRAME)
                assert(theron_v1_host_audio_clock_next_frame(&bridge));
            else assert(r==THERON_NATIVE_GAME_TIMED_STEP || r==THERON_NATIVE_GAME_TIMED_SCENE_CALL);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
    }
    assert(r==THERON_NATIVE_GAME_TIMED_SCENE_CALL && host.cpu.pc==0xa1d8u);
    assert(host.cpu.sp==0xf0 && ram[1]==0x76 && ram[2]==0x98);
    free(track); free(ram); free(cd); free(vdc);
    puts("Timed native scene clip: mapper through finish and resumed inline return");
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    if(!jp) return 77;
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",36);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",37);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",38);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",39);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",40);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",41);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",42);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",43);
    run(jp,"b7afb338ad31be1025b53f9aff12d73a",44);
    return 0;
}
