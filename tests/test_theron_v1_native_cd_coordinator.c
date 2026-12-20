#include "theron_v1_syscard_psg_dispatch.h"
#include "theron_v1_syscard_cdda_fade.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_native_save_manager.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_boot.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned psg_balance_writes;
static uint8_t psg_balance;
static bool read_io(void *c,uint32_t a,uint8_t *v)
{ (void)c; if (a<0x1fe000u || a>0x1fffffu) return false; *v=0; return true; }
static bool write_io(void *c,uint32_t a,uint8_t v)
{ (void)c; if (a==0x1fe801u) { ++psg_balance_writes; psg_balance=v; }
  return a>=0x1fe800u && a<0x1ff000u; }
static bool sample_irq(void *context,uint8_t p,TheronV1CpuIrqSample *s)
{
    TheronV1SceneColdMappedBus *bus=context;
    uint8_t mask,status;
    if (!theron_v1_scene_cold_bus_read(bus,0x1402,&mask) ||
        !theron_v1_scene_cold_bus_read(bus,0x1403,&status)) return false;
    *s=(TheronV1CpuIrqSample){p,(uint8_t)(~mask&7u),(uint8_t)(status&7u)};
    return true;
}
static bool speed(void *c,bool h) { (void)c; (void)h; return true; }
static bool scan(void *c,TheronV1HostScanEvent e,unsigned l,int f)
{ (void)c; (void)e; (void)l; (void)f; return true; }
static uint8_t *load(const char *path,size_t *size)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *p=malloc((size_t)n); assert(p);
    assert(fread(p,1,(size_t)n,f)==(size_t)n); fclose(f);
    *size=(size_t)n; return p;
}
/* The caller owns clock advancement and IRQ sampling at each source
 * instruction boundary. This capture has no interrupt during the short
 * entry prefix; fail if that changes instead of masking it. */
static void loaded_entry(TheronV1ColdStage2Timed *t)
{
    TheronV1SceneColdHost *h=t->host;
    uint8_t previous=h->cpu.p;
    unsigned balance_before=psg_balance_writes;
    bool irq_setup_done=false;
    for (unsigned i=0;i<32;i++) {
        TheronV1CpuIrqSample sample;
        assert(sample_irq(&h->bus,previous,&sample));
        assert(!theron_v1_cpu_irq_vector(sample));
        uint8_t p=h->cpu.p;
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&h->bus,&h->cpu,&cycles);
        assert(r!=THERON_LOADED_ENTRY_INVALID && cycles);
        previous=p;
        uint64_t remaining=(uint64_t)cycles*3u;
        while (remaining) {
            uint64_t used=0;
            TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(t->audio,remaining,8,&used);
            assert(used<=remaining); remaining-=used;
            if (z==THERON_V1_CLOCK_BRIDGE_FRAME)
                assert(theron_v1_cold_stage2_timed_next_frame(t));
            else assert(z==THERON_V1_CLOCK_BRIDGE_ADVANCED && !remaining);
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        if (r==THERON_LOADED_ENTRY_CALL) {
            uint8_t lo,hi,saved;
            assert(h->cpu.pc==0x8000 && h->cpu.sp==0xfc);
            assert(h->bus.mpr[3]==0x81 && h->bus.mpr[4]==0x84);
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x21fd,&lo) && lo==0x13);
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x21fe,&hi) && hi==0x40);
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x21ff,&saved) && saved==0x84);
        }
        if (h->cpu.pc==0x8006) {
            uint8_t cr,mask;
            assert(irq_setup_done && h->cpu.pc==0x8006 && h->cpu.sp==0xfc);
            assert(psg_balance_writes==balance_before+1 && psg_balance==0);
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x20f3,&cr) && !(cr&0xc0));
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x20f5,&mask) && !mask);
            return;
        }
        if (h->cpu.pc==0x8003) {
            uint8_t cr,mask;
            assert(h->cpu.sp==0xfc);
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x20f3,&cr) && !(cr&0xc0));
            assert(theron_v1_scene_cold_bus_read(&h->bus,0x20f5,&mask) && !mask);
            irq_setup_done=true;
        }
    }
    assert(!"loaded entry did not reach JSR");
}
/* Exercise the reset's real $407E/$4090 caller with authenticated Track 02
 * source bytes. This focused fixture enters the caller directly. */
static void verify_reset_read(TheronV1ColdStage2Timed *t,TheronV1CdMedia *media,
    TheronV1CdDrive *drive,uint8_t *ram,const uint8_t *raw,size_t raw_size,bool jp)
{
    TheronV1SceneColdHost *h=t->host;
    TheronV1SceneColdMappedBus *b=&h->bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    memcpy(b->mpr,mpr,sizeof mpr);
    /* Supply the original bank-$80 reset caller for this focused test.
     * Its source extent is distinct from the sector read by the caller. */
    unsigned first=(0x1ef800u+0x4000u)/2048u;
    uint8_t sector[2048];
    for (unsigned k=0;k<4;k++) {
        assert(theron_v1_cd_media_read_sector(media,first+k,sector));
        for (unsigned j=0;j<2048;j++)
            assert(theron_v1_scene_cold_bus_write(b,(uint16_t)(0x4000u+k*2048u+j),sector[j]));
    }
    h->cpu=(TheronV1ColdCpu){.pc=0x407e,.sp=0xff,.p=4};
    unsigned cycles;
    for (unsigned i=0;i<32 && h->cpu.pc!=0xe009;i++) {
        assert(theron_v1_native_stage_call_step(b,&h->cpu,&cycles));
        uint64_t remaining=(uint64_t)cycles*3u;
        while (remaining) {
            uint64_t used=0;
            TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(t->audio,remaining,8,&used);
            assert(used<=remaining); remaining-=used;
            if (z==THERON_V1_CLOCK_BRIDGE_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(t));
            else assert(z==THERON_V1_CLOCK_BRIDGE_ADVANCED);
        }
    }
    assert(h->cpu.pc==0xe009 && h->cpu.sp==0xfd && ram[0x1fe]==0x92 && ram[0x1ff]==0x40);
    t->service_wait=true;
    TheronV1NativeCdCoordinator owner={0};
    assert(theron_v1_native_cd_begin(&owner,t));
    uint8_t previous=h->cpu.p;
    for (unsigned i=0;i<10000000;i++) {
        TheronV1CpuIrqSample sample;
        assert(sample_irq(b,previous,&sample));
        uint8_t p=h->cpu.p;
        bool debt=t->pending_master!=0, irq=owner.irq_active;
        uint16_t vec=0;
        TheronV1NativeCdResult result=theron_v1_native_cd_step(&owner,
            THERON_CPU_CLOCK_HIGH,sample,8,&vec);
        if (irq && !owner.irq_active) previous=h->cpu.p;
        else if (!debt && !irq && !owner.irq_active) previous=p;
        if (result==THERON_NATIVE_CD_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(t));
        else if (result==THERON_NATIVE_CD_READY) {
            unsigned lba=((unsigned)(drive->command[1]&31u)<<16)|
                ((unsigned)drive->command[2]<<8)|drive->command[3];
            assert(h->cpu.pc==0x4093 && h->cpu.sp==0xff && !t->service_wait);
            assert(drive->phase==THERON_CD_BUS_FREE && !drive->unsupported &&
                drive->active_media==media && drive->command[4]==1);
            /* Independently check the emitted READ(6), TOC translation and
             * complete destination against the original raw Mode 1 sector. */
            assert(drive->command[0]==0x08);
            assert(drive->active_start==(jp ? 3738u : 3234u));
            assert(lba==(jp ? 3740u : 3236u));
            size_t raw_offset=((jp ? 224u : 225u)+2u)*2352u+16u;
            assert(raw_offset+sizeof sector<=raw_size);
            assert(theron_v1_cd_media_read_sector(media,2,sector));
            assert(!memcmp(sector,raw+raw_offset,sizeof sector));
            assert(!memcmp(ram+0x1800,raw+raw_offset,sizeof sector));
            return;
        } else assert(result==THERON_NATIVE_CD_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(!"reset CD read did not return");
}
/* Controlled entry into the authentic resident serializer. This verifies
 * the real CD service and media transfer, without claiming a natural UI
 * caller or synthesizing any game program bytes. */
static void verify_save_read(TheronV1ColdStage2Timed *t,TheronV1CdMedia *media,
    TheronV1CdDrive *drive,bool jp)
{
    TheronV1SceneColdHost *h=t->host;
    TheronV1SceneColdMappedBus *b=&h->bus;
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6d,0};
    memcpy(b->mpr,mpr,sizeof mpr);
    uint8_t sector[2048],actual;
    /* The resident program occupies four original Track 02 sectors. */
    unsigned first=55u;
    for (unsigned k=0;k<4;k++) {
        assert(theron_v1_cd_media_read_sector(media,first+k,sector));
        for (unsigned j=0;j<2048;j++)
            assert(theron_v1_scene_cold_bus_write(b,(uint16_t)(0xc000u+k*2048u+j),sector[j]));
    }
    assert(theron_v1_scene_cold_bus_write(b,0x267c,0x86));
    assert(theron_v1_scene_cold_bus_write(b,0x20f9,0));
    assert(theron_v1_scene_cold_bus_write(b,jp ? 0x2dfc : 0x2dfd,1));
    unsigned delta=jp ? 0x1b2u : 0u;
    h->cpu=(TheronV1ColdCpu){.pc=(uint16_t)(0xde21u-delta),.sp=0xff,.p=4};
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,t,sample_irq,b,h->cpu.p));
    bool called=false;
    for (unsigned i=0;i<100 && !called;i++) {
        uint16_t vector=0;
        TheronV1NativeGameTimedResult r=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (r==THERON_NATIVE_GAME_TIMED_FRAME)
            assert(theron_v1_cold_stage2_timed_next_frame(t));
        else if (r==THERON_NATIVE_GAME_TIMED_SERVICE) {
            assert(h->cpu.pc==0xe009 && h->cpu.sp==0xfc && t->service_wait);
            assert(theron_v1_native_save_manager_cd_request(b,h->cpu.sp));
            called=true;
        } else assert(r==THERON_NATIVE_GAME_TIMED_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(called);
    TheronV1NativeCdCoordinator owner={0};
    assert(theron_v1_native_cd_begin(&owner,t));
    uint8_t previous=h->cpu.p;
    for (unsigned i=0;i<10000000;i++) {
        TheronV1CpuIrqSample sample;
        assert(sample_irq(b,previous,&sample));
        uint8_t p=h->cpu.p;
        bool debt=t->pending_master!=0,irq=owner.irq_active;
        uint16_t vec=0;
        TheronV1NativeCdResult result=theron_v1_native_cd_step(&owner,
            THERON_CPU_CLOCK_HIGH,sample,8,&vec);
        if (irq && !owner.irq_active) previous=h->cpu.p;
        else if (!debt && !irq && !owner.irq_active) previous=p;
        if (result==THERON_NATIVE_CD_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(t));
        else if (result==THERON_NATIVE_CD_READY) {
            assert(h->cpu.pc==(uint16_t)(0xdf29u-delta) && h->cpu.sp==0xfe);
            assert(!t->service_wait && drive->phase==THERON_CD_BUS_FREE && !drive->unsupported);
            assert(drive->active_media==media && drive->command[0]==8 && drive->command[4]==4);
            unsigned lba=((unsigned)(drive->command[1]&31u)<<16)|
                ((unsigned)drive->command[2]<<8)|drive->command[3];
            assert(lba-drive->active_start==0x3c3u);
            for (unsigned k=0;k<4;k++) {
                assert(theron_v1_cd_media_read_sector(media,0x3c3u+k,sector));
                for (unsigned j=0;j<2048;j++) {
                    assert(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4000u+2048u*k+j),&actual));
                    assert(actual==sector[j]);
                }
            }
            assert(theron_v1_native_game_timed_service_resume(&game,h->cpu.p));
            /* The bridge arms this only after a successful game save read.
             * Continue the same live CPU and actual transferred sector. */
            game.save_boot_phase=1u;
            for (unsigned k=0;k<8 && h->cpu.pc!=0x4000;k++) {
                uint16_t vector=0;
                TheronV1NativeGameTimedResult z=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if (z==THERON_NATIVE_GAME_TIMED_FRAME)
                    assert(theron_v1_cold_stage2_timed_next_frame(t));
                else assert(z==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (t->audio->audio->pending)
                    assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(h->cpu.pc==0x4000 && h->cpu.sp==0xff);
            bool fade=false;
            for(unsigned k=0;k<10000 && !fade;k++) {
                uint16_t vector=0;
                TheronV1NativeGameTimedResult z=theron_v1_native_game_timed_step(
                    &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                if(z==THERON_NATIVE_GAME_TIMED_FRAME)
                    assert(theron_v1_cold_stage2_timed_next_frame(t));
                else if(z==THERON_NATIVE_GAME_TIMED_SERVICE) {
                    assert(h->cpu.pc==0xe02d && h->cpu.sp==0xfd && t->service_wait);
                    assert(game.save_boot_phase==3u);
                    fade=true;
                } else assert(z==THERON_NATIVE_GAME_TIMED_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while(t->audio->audio->pending)
                    assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(fade);
            for(unsigned k=0;k<15;k++) {
                unsigned cycles=0;
                TheronV1CddaFadeResult z=theron_v1_syscard_cdda_fade_step(b,&h->cpu,&cycles);
                assert(z!=THERON_CDDA_FADE_INVALID && cycles);
                uint64_t remaining=cycles*3u;
                while(remaining) {
                    uint64_t used=0;
                    TheronV1HostAudioClockResult a=theron_v1_host_audio_clock_advance(
                        t->audio,remaining,8,&used);
                    assert(used<=remaining); remaining-=used;
                    if(a==THERON_V1_CLOCK_BRIDGE_FRAME)
                        assert(theron_v1_cold_stage2_timed_next_frame(t));
                    else assert(a==THERON_V1_CLOCK_BRIDGE_ADVANCED);
                    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                    while(t->audio->audio->pending)
                        assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                }
                if(z==THERON_CDDA_FADE_RETURN) {
                    assert(h->cpu.pc==0x4012 && h->cpu.sp==0xff);
                    t->service_wait=false;
                    game.save_boot_phase=4u;
                    assert(theron_v1_native_game_timed_service_resume(&game,h->cpu.p));
                    bool psg=false;
                    for(unsigned j=0;j<20 && !psg;j++) {
                        uint16_t vector=0;
                        TheronV1NativeGameTimedResult q=theron_v1_native_game_timed_step(
                            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
                        if(q==THERON_NATIVE_GAME_TIMED_FRAME)
                            assert(theron_v1_cold_stage2_timed_next_frame(t));
                        else if(q==THERON_NATIVE_GAME_TIMED_SERVICE) {
                            assert(h->cpu.pc==0xe0d8 && h->cpu.sp==0xfd && t->service_wait);
                            assert(game.save_boot_phase==5u && h->cpu.a==1);
                            psg=true;
                        } else assert(q==THERON_NATIVE_GAME_TIMED_STEP);
                        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                        while(t->audio->audio->pending)
                            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                    }
                    assert(psg);
                    /* A crossed caller must not enter the shared PSG service. */
                    uint8_t saved;
                    assert(theron_v1_scene_cold_bus_read(b,0x21fe,&saved));
                    assert(theron_v1_scene_cold_bus_write(b,0x21fe,0x14));
                    unsigned rejected_cycles=123;
                    TheronV1ColdCpu before=h->cpu;
                    assert(theron_v1_syscard_psg_dispatch_step(b,&h->cpu,&rejected_cycles)==
                        THERON_PSG_DISPATCH_INVALID);
                    assert(!memcmp(&before,&h->cpu,sizeof before) && rejected_cycles==123);
                    assert(theron_v1_scene_cold_bus_write(b,0x21fe,saved));
                    bool done=false;
                    for(unsigned j=0;j<200 && !done;j++) {
                        unsigned cycles=0;
                        uint16_t at=h->cpu.pc; uint8_t sp=h->cpu.sp;
                        TheronV1PsgDispatchResult q=theron_v1_syscard_psg_dispatch_step(b,&h->cpu,&cycles);
                        if(q==THERON_PSG_DISPATCH_INVALID || !cycles)
                            fprintf(stderr,"PSG invalid pc=%04x sp=%02x step=%u mpr6=%02x\n",at,sp,j,b->mpr[6]);
                        assert(q!=THERON_PSG_DISPATCH_INVALID && cycles);
                        uint64_t remaining=cycles*3u;
                        while(remaining) {
                            uint64_t used=0;
                            TheronV1HostAudioClockResult a=theron_v1_host_audio_clock_advance(
                                t->audio,remaining,8,&used);
                            assert(used<=remaining); remaining-=used;
                            if(a==THERON_V1_CLOCK_BRIDGE_FRAME)
                                assert(theron_v1_cold_stage2_timed_next_frame(t));
                            else assert(a==THERON_V1_CLOCK_BRIDGE_ADVANCED);
                            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                            while(t->audio->audio->pending)
                                assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                        }
                        if(q==THERON_PSG_DISPATCH_RETURN) {
                            assert(h->cpu.pc==0x4019 && h->cpu.sp==0xff && b->mpr[6]==0x6d);
                            done=true;
                        }
                    }
                    assert(done);
                    fprintf(stderr,"save CD prefix, fade and PSG returned region=%s LBA=%u steps=%u\n",jp ? "JP" : "US",lba,i);
                    return;
                }
            }
            assert(!"save boot fade did not return");
            return;
        } else {
            if (result!=THERON_NATIVE_CD_STEP)
                fprintf(stderr,"save CD result=%d PC=%04x phase=%u drive=%u vector=%04x\n",
                    result,h->cpu.pc,t->cd_prefix_phase,drive->phase,vec);
            assert(result==THERON_NATIVE_CD_STEP);
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(!"save CD read did not return");
}
/* Start the public bridge normally and wait for its real CD_EXEC handoff.
 * Only then install a controlled CPU entry into the authentic serializer.
 * This tests dispatch and return ownership, without claiming UI reachability. */
static void verify_public_save_read(TheronV1NativeBootBridge *bridge,
    TheronV1CdMedia *media,bool jp)
{
    TheronV1NativeSnapshot snap;
    TheronV1NativeColdStage2 *stage=theron_v1_native_boot_bridge_stage(bridge);
    assert(stage);
    TheronV1ColdStage2Timed *t=&stage->stage2;
    TheronV1SceneColdHost *h=&stage->runtime.host;
    TheronV1SceneColdMappedBus *b=&h->bus;
    bool loaded=false;
    for (unsigned i=0;i<20000000;i++) {
        assert(theron_v1_native_boot_bridge_snapshot(bridge,&snap));
        if (snap.phase==THERON_NATIVE_PHASE_LOADED) { loaded=true; break; }
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else if (r!=THERON_BOOT_BRIDGE_STEP) {
            fprintf(stderr,"boot bridge result=%d phase=%d pc=%04x\n",r,snap.phase,snap.cpu.pc);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(loaded && snap.cpu.pc==0x4000);
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6d,0};
    memcpy(b->mpr,mpr,sizeof mpr);
    uint8_t sector[2048],actual;
    for (unsigned k=0;k<4;k++) {
        assert(theron_v1_cd_media_read_sector(media,55u+k,sector));
        for (unsigned j=0;j<2048;j++)
            assert(theron_v1_scene_cold_bus_write(b,(uint16_t)(0xc000u+k*2048u+j),sector[j]));
    }
    assert(theron_v1_scene_cold_bus_write(b,0x267c,0x86));
    assert(theron_v1_scene_cold_bus_write(b,jp ? 0x2dfc : 0x2dfd,1));
    assert(theron_v1_scene_cold_bus_write(b,0x20f9,0));
    unsigned delta=jp ? 0x1b2u : 0u;
    h->cpu=(TheronV1ColdCpu){.pc=(uint16_t)(0xde21u-delta),.sp=0xff,.p=4};
    bool cd=false,returned=false;
    for (unsigned i=0;i<10000000;i++) {
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(bridge,32);
        assert(theron_v1_native_boot_bridge_snapshot(bridge,&snap));
        if (snap.phase==THERON_NATIVE_PHASE_CD) cd=true;
        if (cd && snap.phase==THERON_NATIVE_PHASE_LOADED &&
            snap.cpu.pc==(uint16_t)(0xdf29u-delta)) {
            assert(snap.cpu.sp==0xfe);
            for (unsigned k=0;k<4;k++) {
                assert(theron_v1_cd_media_read_sector(media,0x3c3u+k,sector));
                for (unsigned j=0;j<2048;j++) {
                    assert(theron_v1_scene_cold_bus_read(b,(uint16_t)(0x4000u+2048u*k+j),&actual));
                    assert(actual==sector[j]);
                }
            }
        }
        if (cd && snap.phase==THERON_NATIVE_PHASE_LOADED &&
            snap.cpu.pc==(uint16_t)(0xdf2au-delta)) {
            assert(snap.cpu.sp==0xff);
            returned=true;
            fprintf(stderr,"public save CD returned %s after %u steps\n",jp ? "JP" : "US",i);
            break;
        }
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else if (r!=THERON_BOOT_BRIDGE_STEP) {
            fprintf(stderr,"save bridge r=%d phase=%d pc=%04x sp=%02x\n",
                r,snap.phase,snap.cpu.pc,snap.cpu.sp);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (t->audio->audio->pending)
            assert(theron_v1_adpcm_schedule_mix(t->audio->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(cd && returned);
}
/* IRQ entry pushes P with B clear. All other restored state remains strict. */
static void test_irq_resume_status(void)
{
    TheronV1SceneColdHost host={0};
    TheronV1HostAudioClockBridge *audio=calloc(1,sizeof *audio);
    TheronV1HostLineClock *line=calloc(1,sizeof *line);
    TheronV1AdpcmSchedule schedule={0};
    TheronV1ColdStage2Timed stage={0};
    assert(audio && line);
    host.bound=true; host.bus.bound=true;
    audio->line=line; audio->audio=&schedule;
    stage.bound=true; stage.host=&host; stage.audio=audio;
    host.cpu=(TheronV1ColdCpu){.pc=0x1234,.p=0x80,.sp=0xfe};
    TheronV1ColdCpu before=host.cpu; before.p=0x90;
    TheronV1NativeCdCoordinator cd={.stage=&stage,.interrupted=before,.active=true,.external=true};
    TheronV1NativeBmCoordinator bm={.stage=&stage,.interrupted=before,.active=true,.external=true};
    host.cpu.p=0x81;
    assert(!theron_v1_native_cd_irq_resume(&cd));
    assert(!theron_v1_native_bm_irq_resume(&bm,THERON_CPU_CLOCK_HIGH));
    host.cpu.p=0x80;
    assert(theron_v1_native_cd_irq_resume(&cd));
    assert(theron_v1_native_bm_irq_resume(&bm,THERON_CPU_CLOCK_HIGH));
    free(line); free(audio);
}
int main(int argc,char **argv)
{
    test_irq_resume_status();
    assert(argc==6);
    size_t n2,n19;
    uint8_t *t2=load(argv[1],&n2),*t19=load(argv[3],&n19);
    TheronV1CdToc toc={0}; FILE *f=fopen(argv[5],"r"); assert(f);
    assert(fscanf(f,"%u %u",&toc.count,&toc.leadout)==2 && toc.count<=99);
    for (unsigned i=0;i<toc.count;i++) {
        unsigned n,c,l; assert(fscanf(f,"%u %u %u",&n,&c,&l)==3);
        toc.tracks[i]=(TheronV1CdTocTrack){n,c,l};
    }
    fclose(f);
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    assert(theron_v1_scene_cold_bootstrap_read(t2,n2,argv[2],&profile->scene_cold_bootstrap));
    profile->assets_verified=1; memcpy(profile->graphics_md5,argv[2],33);
    uint8_t *ram=calloc(1,8192),*cd=calloc(1,262144),backup[2048]={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(ram && cd && vdc);
    memcpy(backup,"HUBM",4); backup[4]=0; backup[5]=0x88; backup[6]=0x10; backup[7]=0x80;
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,sizeof backup,
        NULL,0,read_io,write_io,NULL};
    TheronV1VdcDisplayClock display={0}; TheronV1VcePalettePorts vce={0};
    TheronV1AdpcmSchedule audio={0}; uint8_t control=0;
    theron_v1_vdc_device_init(vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    TheronV1CdMedia *m2=theron_v1_cd_media_open(t2,n2,argv[2]);
    TheronV1CdMedia *m19=theron_v1_cd_media_open_track19(t19,n19,argv[4]);
    TheronV1CdDrive drive={0};
    assert(m2 && m19 && theron_v1_cd_drive_bind_disc(&drive,m2,m19,&toc));
    TheronV1NativePowerOn *power=calloc(1,sizeof *power); assert(power);
    assert(theron_v1_native_power_on_bind(power,&storage,&drive,&display,&vce,
        &control,&audio,scan,NULL));
    assert(theron_v1_host_physical_pad_publish(&power->pad,8,true));
    if (getenv("FIRESTAFF_THERON_VERIFY_PUBLIC_SAVE_CD")) {
        bool jp=strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0;
        TheronV1NativeGameEntryIo io={jp ? 0x57 : 0x58,jp ? 0x57 : 0x58,{8,0,0,0,0}};
        TheronV1NativeBootBridge *bridge=theron_v1_native_boot_bridge_open(
            power,profile,&io,jp ? 306u : 18u,0);
        assert(bridge);
        verify_public_save_read(bridge,m2,jp);
        theron_v1_native_boot_bridge_close(bridge);
        theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
        free(power); free(vdc); free(ram); free(cd); free(profile); free(t2); free(t19);
        return 0;
    }
    TheronV1ColdMemoryValidity *valid=malloc(sizeof *valid); assert(valid);
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,1365,0));
    assert(!theron_v1_native_game_abi_power_init(power,valid,profile,0,8));
    /* Paired $4002 captures report 6/102 high-speed CPU ticks
     * into the line (US/JP), with all IRQs enabled and none pending. */
    bool jp=strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0;
    assert(theron_v1_native_game_abi_power_init(power,valid,profile,jp ? 306u : 18u,0));
    /* Paired upstream $4002 captures used a held RUN sample.
     * These inputs describe this capture timeline only. */
    TheronV1NativeGameEntryIo io={jp ? 0x57 : 0x58,jp ? 0x57 : 0x58,{8,0,0,0,0}};
    assert(!theron_v1_native_game_entry_io_init(&power->bus,NULL));
    assert(theron_v1_native_game_entry_io_init(&power->bus,&io));
    assert(power->cpu.pc==0x4002 && power->cpu.p==0x81);
    assert(power->line.display->scan.line==(strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0 ? 228u : 221u));
    assert(power->line.display->scan.display_height==240);
    assert(power->line.display->scan.vblank_counter==257);
    assert(vdc->ports.registers[5]==0x88 && vdc->ports.selected==2 && control==4);
    assert(vdc->unavailable_words==THERON_V1_VDC_VRAM_WORDS);
    TheronV1NativeColdStage2 *stage=calloc(1,sizeof *stage); assert(stage);
    assert(theron_v1_native_power_on_stage2_handoff(power,stage,profile,speed,NULL,THERON_CPU_CLOCK_HIGH));
    assert(power->handed_off && stage->runtime.host.cpu.pc==0x4002);
    assert(stage->runtime.host.bus.validity==valid);
    TheronV1ColdStage2Timed *timed=&stage->stage2;
    TheronV1SceneColdHost *host=&stage->runtime.host;
    if (getenv("FIRESTAFF_THERON_VERIFY_SAVE_CD")) {
        verify_save_read(timed,m2,&drive,jp);
        free(valid); theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
        free(stage); free(power); free(vdc); free(ram); free(cd); free(profile); free(t2); free(t19);
        return 0;
    }
    TheronV1NativeGameTimed game;
    assert(theron_v1_native_game_timed_bind(&game,timed,sample_irq,&host->bus,host->cpu.p));
    assert(!theron_v1_native_game_timed_service_resume(&game,0));
    unsigned steps=0, services=0;
    bool saw_irq=false, returned=false;
    TheronV1ColdCpu interrupted={0};
    bool cd_done=false; unsigned reads=0;
    while (steps++<20000000 && !cd_done) {
        uint16_t vector=0;
        TheronV1ColdCpu before=host->cpu;
        bool active=game.irq.entered;
        TheronV1NativeGameTimedResult step=theron_v1_native_game_timed_step(
            &game,THERON_CPU_CLOCK_HIGH,8,&vector);
        if (!active && game.irq.entered) { saw_irq=true; interrupted=before; }
        if (!returned && active && !game.irq.entered) {
            assert(host->cpu.pc==interrupted.pc && host->cpu.sp==interrupted.sp &&
                host->cpu.p==interrupted.p && host->cpu.a==interrupted.a &&
                host->cpu.x==interrupted.x && host->cpu.y==interrupted.y);
            returned=true;
        }
        if (step==THERON_NATIVE_GAME_TIMED_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(timed));
        } else if (step==THERON_NATIVE_GAME_TIMED_SERVICE) {
            if (host->cpu.pc==0xe057 || host->cpu.pc==0xe04b || host->cpu.pc==0xe051) {
                TheronV1ColdStage2TimedResult br=theron_v1_cold_stage2_timed_startup_service_begin(timed,speed,NULL);
                if (br!=THERON_STAGE2_TIMED_WAIT) { fprintf(stderr,"start service=%d pc=%04x call=%d wait=%d p=%02x\\n",br,host->cpu.pc,timed->startup_call_active,timed->service_wait,host->cpu.p); abort(); }
                bool done=false;
                for (unsigned j=0;j<10000 && !done;j++) {
                    uint64_t used=0;
                    TheronV1ColdStage2TimedResult z=theron_v1_cold_stage2_timed_service_advance(timed,1000,8,&used);
                    if (z==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                    else assert(z==THERON_STAGE2_TIMED_READY);
                    z=theron_v1_cold_stage2_timed_startup_service_poll(timed);
                    if (z==THERON_STAGE2_TIMED_READY) {
                        assert(theron_v1_native_game_timed_service_resume(&game,host->cpu.p)); done=true;
                    } else assert(z==THERON_STAGE2_TIMED_WAIT);
                    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                    while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                }
                assert(done); continue;
            }
            if (host->cpu.pc==0xe07b) {
                uint8_t prev=host->cpu.p;
                unsigned n=0;
                for (;n<2000000;n++) {
                    TheronV1CpuIrqSample sample;
                    assert(sample_irq(&host->bus,prev,&sample));
                    uint16_t vec=theron_v1_cpu_irq_vector(sample);
                    if (vec) {
                        TheronV1NativeResetIrqEntry e={0};
                        assert(vec==0xfff8 && theron_v1_native_irq1_enter_live(&host->bus,&host->cpu,
                            &stage->runtime.audio,THERON_CPU_CLOCK_HIGH,sample,&e,8));
                        for (unsigned j=0;j<100000;j++) {
                            if (timed->audio->line->between_frames) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                            int ir=theron_v1_native_irq1_step_live(&host->bus,&host->cpu,
                                &stage->runtime.audio,THERON_CPU_CLOCK_HIGH,&e,8);
                            if (ir<0 || (ir==1 && !e.completed)) {
                                fprintf(stderr,"COLOR IRQ boundary/error r=%d pc=%04x dispatched=%d step=%u\n",ir,host->cpu.pc,e.dispatched,n);
                                abort();
                            }
                            if (ir==1) break;
                        }
                        prev=host->cpu.p;
                    }
                    uint8_t p=host->cpu.p;
                    TheronV1ColdStage2TimedResult z=theron_v1_cold_stage2_timed_colors_wait_step(timed,THERON_CPU_CLOCK_HIGH,8);
                    prev=p;
                    if (z==THERON_STAGE2_TIMED_FRAME) {
                        do {
                            assert(theron_v1_cold_stage2_timed_next_frame(timed));
                            z=theron_v1_cold_stage2_timed_drain(timed,8);
                        } while (z==THERON_STAGE2_TIMED_FRAME);
                        assert(z==THERON_STAGE2_TIMED_READY);
                    }
                    else if (z==THERON_STAGE2_TIMED_READY) {
                        assert(theron_v1_native_game_timed_service_resume(&game,host->cpu.p)); break;
                    } else if (z!=THERON_STAGE2_TIMED_STEP) { fprintf(stderr,"colors z=%d pc=%04x p=%02x active=%d waiting=%d pending=%llu\\n",z,host->cpu.pc,host->cpu.p,timed->colors_wait_active,timed->service_wait,(unsigned long long)timed->pending_master); abort(); }
                    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                    while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                }
                assert(n<2000000);

                continue;
            }
            if (host->cpu.pc==0xe009 || host->cpu.pc==0xe00f) {
                TheronV1NativeCdCoordinator cd_owner={0};
                assert(theron_v1_native_cd_begin(&cd_owner,timed));
                uint8_t prev=game.previous_p;
                for (unsigned j=0;j<10000000;j++) {
                    TheronV1CpuIrqSample sample;
                    assert(sample_irq(&host->bus,prev,&sample));
                    uint8_t p=host->cpu.p;
                    bool instruction=!timed->pending_master && !cd_owner.irq.remaining_master &&
                        !cd_owner.irq.completed && !cd_owner.irq.dispatched;
                    uint16_t vec=0;
                    TheronV1NativeCdResult r=theron_v1_native_cd_step(&cd_owner,
                        THERON_CPU_CLOCK_HIGH,sample,8,&vec);
                    if (instruction) prev=p;
                    if (r==THERON_NATIVE_CD_FRAME) {
                        assert(theron_v1_cold_stage2_timed_next_frame(timed));
                    } else if (r==THERON_NATIVE_CD_HANDOFF) {
                        assert(host->cpu.pc==0x4000 && host->cpu.sp==0xff && !timed->service_wait);
                        assert(drive.phase==THERON_CD_BUS_FREE && !drive.unsupported);
                        /* CD_EXEC loads the 17-sector executable into the
                         * live MPR window before resetting SP and jumping. */
                        uint8_t expected[2048], actual;
                        unsigned lba=((unsigned)(drive.command[1]&31u)<<16) |
                            ((unsigned)drive.command[2]<<8) | drive.command[3];
                        unsigned count=drive.command[4] ? drive.command[4] : 256u;
                        assert(count==17 && drive.active_media==m2);
                        for (unsigned k=0;k<count;k++) {
                            assert(theron_v1_cd_media_read_sector(m2,lba-drive.active_start+k,expected));
                            for (unsigned j=0;j<2048;j++) {
                                assert(theron_v1_scene_cold_bus_read(&host->bus,
                                    (uint16_t)(0x4000u+k*2048u+j),&actual));
                                assert(actual==expected[j]);
                            }
                        }
                        assert(reads==1);
                        loaded_entry(timed);
                        verify_reset_read(timed,m2,&drive,ram,t2,n2,jp);
                        cd_done=true; break;
                    } else if (r==THERON_NATIVE_CD_READY) {
                        assert(host->cpu.pc==0x40d0 && !timed->service_wait);
                        assert(drive.phase==THERON_CD_BUS_FREE && !drive.unsupported);
                        uint8_t sector[2048];
                        unsigned lba=((unsigned)(drive.command[1]&31u)<<16) |
                            ((unsigned)drive.command[2]<<8) | drive.command[3];
                        unsigned count=drive.command[4] ? drive.command[4] : 256u;
                        assert(drive.active_media==m2 && drive.next_lba==lba+count);
                        /* The source increments $20FA/$20FB as it transfers
                         * into main RAM. Verify the complete live payload
                         * against the authenticated sectors. */
                        unsigned end=ram[0xfa]|((unsigned)ram[0xfb]<<8);
                        assert(count==2 && end==0x3f00u);
                        /* The final page exits before incrementing $20FB. */
                        unsigned dest=end+256u-count*2048u;
                        assert(dest>=0x2000u && end+256u<=0x4000u);
                        for (unsigned k=0;k<count;k++) {
                            assert(theron_v1_cd_media_read_sector(m2,lba-drive.active_start+k,sector));
                            if (memcmp(ram+dest-0x2000u+k*2048u,sector,sizeof sector)) {
                                unsigned mismatch=0;
                                while (mismatch<2048 && ram[dest-0x2000u+k*2048u+mismatch]==sector[mismatch]) mismatch++;
                                fprintf(stderr,"mismatch sector=%u offset=%u got=%02x expected=%02x dest=%x end=%x lba=%u\n",
                                    k,mismatch,ram[dest-0x2000u+k*2048u+mismatch],sector[mismatch],dest,end,lba);
                                abort();
                            }
                        }
                        assert(theron_v1_native_game_timed_service_resume(&game,prev));
                        ++reads; break;
                    } else if (r!=THERON_NATIVE_CD_STEP) {
                        fprintf(stderr,"CD result=%d PC=%04x vector=%04x phase=%u drive=%u\n",
                            r,host->cpu.pc,vec,timed->cd_prefix_phase,drive.phase);
                        abort();
                    }
                    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                    while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
                }
                assert(cd_done || reads==1); continue;
            }
            services++;
            TheronV1ColdStage2TimedResult (*poll)(TheronV1ColdStage2Timed *);
            bool deleting=host->cpu.pc==0xe054;
            assert(host->cpu.pc==0xe04e || deleting);
            TheronV1NativeBmCoordinator bm={0};
            assert(theron_v1_native_bm_begin(&bm,timed,deleting,THERON_CPU_CLOCK_HIGH));
            uint8_t prev=game.previous_p;
            bool waiting=false;
            for (unsigned j=0;j<10000;j++) {
                TheronV1CpuIrqSample sample;
                assert(sample_irq(&host->bus,prev,&sample));
                uint8_t p=host->cpu.p;
                TheronV1NativeBmResult r=theron_v1_native_bm_step(&bm,sample,speed,NULL,8);
                prev=p;
                if (r==THERON_NATIVE_BM_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                else if (r==THERON_NATIVE_BM_WAIT) { waiting=true; break; }
                else assert(r==THERON_NATIVE_BM_STEP);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(waiting);
            poll=deleting ? theron_v1_cold_stage2_timed_bm_delete_poll :
                theron_v1_cold_stage2_timed_bm_read_poll;
            bool done=false;
            for (unsigned j=0;j<10000 && !done;j++) {
                uint64_t used=0;
                TheronV1ColdStage2TimedResult a=!deleting ?
                    theron_v1_cold_stage2_timed_bm_read_advance(timed,1000,8,&used) :
                    theron_v1_cold_stage2_timed_bm_delete_advance(timed,1000,8,&used);
                if (a==THERON_STAGE2_TIMED_FRAME) assert(theron_v1_cold_stage2_timed_next_frame(timed));
                else assert(a==THERON_STAGE2_TIMED_READY);
                a=poll(timed);
                if (a==THERON_STAGE2_TIMED_READY) {
                    assert(theron_v1_native_game_timed_service_resume(&game,host->cpu.p));
                    done=true;
                } else assert(a==THERON_STAGE2_TIMED_WAIT);
                int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
                while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
            }
            assert(done);
        } else if (step!=THERON_NATIVE_GAME_TIMED_STEP) {
            fprintf(stderr,"boundary result=%d pc=%04x P=%02x vector=%04x steps=%u irq=%d\n",step,host->cpu.pc,host->cpu.p,vector,steps,game.irq.entered); break;
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(cd_done && saw_irq && returned && services==2 && interrupted.pc==0x40f1);
    assert(backup[0]=='H' && backup[1]=='U' && backup[2]=='B' && backup[3]=='M');
    assert((unsigned)(backup[6]|((unsigned)backup[7]<<8))==0x81b9u);
    fprintf(stderr,"Native CD_EXEC handed off at $4000 after %u steps\n",steps);
    free(valid);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(stage); free(power); free(vdc); free(ram); free(cd); free(profile); free(t2); free(t19);
    return 0;
}
