#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_native_boot_bridge.h"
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
int main(int argc,char **argv)
{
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
    for (unsigned mouse_mode=0;mouse_mode<2;mouse_mode++) {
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
    if (mouse_mode) {
        assert(theron_v1_native_power_on_enable_mouse(power));
        assert(theron_v1_scene_physical_pad_mouse_update(&power->pad,20,-35,1));
    }
    bool jp=strcmp(argv[2],THERON_TRACK02_MD5_JP_BIN)==0;
    TheronV1NativeGameEntryIo io={jp ? 0x57 : 0x58,jp ? 0x57 : 0x58,{8,0,0,0,0}};
    assert(!theron_v1_native_boot_bridge_open(power,profile,&io,1365,0));
    TheronV1NativeBootBridge *bridge=theron_v1_native_boot_bridge_open(
        power,profile,&io,jp ? 306u : 18u,0);
    assert(bridge);
    assert(!theron_v1_native_boot_bridge_enable_game_sources(bridge,t2,n2,"invalid"));
    assert(theron_v1_native_boot_bridge_enable_game_sources(bridge,t2,n2,argv[2]));
    TheronV1NativeColdStage2 *stage=theron_v1_native_boot_bridge_stage(bridge);
    assert(stage && stage->runtime.host.cpu.pc==0x4002);
    if (!mouse_mode) {
        assert(!theron_v1_native_boot_bridge_bind_cdda_cue(bridge,"/nonexistent/invalid.cue"));
        assert(!theron_v1_native_boot_bridge_bind_cdda_clonecd(bridge,"/nonexistent/invalid.ccd","/nonexistent/invalid.img"));
        const char *cue=getenv("FIRESTAFF_THERON_JP_CUE");
        const char *ccd=getenv("FIRESTAFF_THERON_US_CCD"),*img=getenv("FIRESTAFF_THERON_US_IMG");
        if (jp && cue) {
            assert(theron_v1_native_boot_bridge_bind_cdda_cue(bridge,cue));
            assert(drive.cdda && power->adpcm_bus.cdda==drive.cdda);
            assert(!theron_v1_native_boot_bridge_bind_cdda_cue(bridge,cue));
        } else if (!jp && ccd && img) {
            assert(theron_v1_native_boot_bridge_bind_cdda_clonecd(bridge,ccd,img));
            assert(drive.cdda && power->adpcm_bus.cdda==drive.cdda);
            assert(!theron_v1_native_boot_bridge_bind_cdda_clonecd(bridge,ccd,img));
        }
    }

    TheronV1ScenePhysicalPad *pad=theron_v1_native_boot_bridge_pad(bridge);
    assert(pad==&stage->runtime.pad);
    /* Exercise the live mapped guest port after the power-to-stage handoff.
     * Entry shadows remain the supplied capture values throughout. */
    uint8_t port=0;
    TheronV1SceneColdMappedBus *bus=&stage->runtime.host.bus;
    if (mouse_mode) {
        assert(pad->mouse_clock_context==&stage->runtime.line.master.elapsed_master);
        assert(pad->mouse.pending_x==20 && pad->mouse.pending_y==-35);
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3e);
        assert(theron_v1_scene_physical_pad_mouse_update(pad,0,0,0));
    } else {
        assert(theron_v1_host_physical_pad_publish(pad,0x91,true));
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3e);
        assert(theron_v1_scene_cold_bus_write(bus,0x1000,1));
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x36);
        assert(theron_v1_scene_cold_bus_write(bus,0x1000,0));
        assert(theron_v1_host_physical_pad_publish(pad,0x91,false));
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3f);
        assert(theron_v1_host_physical_pad_publish(pad,8,true));
    }
    assert(theron_v1_native_boot_bridge_step(bridge,1)==THERON_BOOT_BRIDGE_ERROR);
    unsigned frames=0,steps=0;
    Theron_V1_Viewport scan_viewport={0};
    uint16_t background_y=0;
    uint32_t *pixels=NULL;
    bool scan_active=false;
    bool mouse_checked=false;
    bool handshake_seen=false, handshake_return_seen=false, command_written=false;
    TheronV1BootBridgeResult r=THERON_BOOT_BRIDGE_STEP;
    while (steps++<20000000 && r!=THERON_BOOT_BRIDGE_BOUNDARY) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (stage->runtime.host.cpu.pc==0xea35) handshake_seen=true;
        if (handshake_seen && stage->runtime.host.cpu.pc==0xe988) handshake_return_seen=true;
        if (stage->runtime.host.cpu.pc==0xe97e) command_written=true;
        if (r==THERON_BOOT_BRIDGE_FRAME) {
            ++frames;
            uint64_t now=stage->runtime.line.master.elapsed_master/3u;
            if (mouse_mode && !mouse_checked && now>pad->mouse.last_latch+30000u) {
                /* Mouse timing must follow the advancing stage clock. */
                uint8_t select=pad->select;
                assert(theron_v1_scene_physical_pad_mouse_update(pad,0,0,1));
                assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3e);
                assert(theron_v1_scene_physical_pad_mouse_update(pad,0,0,0));
                assert(theron_v1_scene_cold_bus_write(bus,0x1000,0));
                assert(theron_v1_scene_cold_bus_write(bus,0x1000,3));
                assert(pad->mouse.last_latch==now);
                assert(pad->mouse.pending_x==0 && pad->mouse.pending_y==0);
                assert(theron_v1_scene_cold_bus_write(bus,0x1000,select));
                mouse_checked=true;
            }
            if (scan_active) {
                assert(!theron_v1_native_boot_bridge_next_frame(bridge));
                assert(theron_v1_native_boot_bridge_scanout_finish(bridge));
                scan_active=false;
                free(pixels); pixels=NULL;
                free(scan_viewport.fb.data); scan_viewport.fb.data=NULL;
            }
            assert(theron_v1_native_boot_bridge_next_frame(bridge));
            if (frames==1) {
                /* Boot VRAM is initially unavailable. Scanout must still
                 * follow the live clock and finish without publishing it. */
                scan_viewport.initialized=1;
                scan_viewport.fb.data=malloc(1); assert(scan_viewport.fb.data);
                scan_viewport.fb.w=scan_viewport.fb.h=scan_viewport.fb.stride=1;
                pixels=calloc(1024u*512u,sizeof *pixels); assert(pixels);
                TheronV1HostScanout scanout={.viewport=&scan_viewport,.vce=&vce,
                    .vce_control=&control,.background_y=&background_y,.staging_rgba=pixels,
                    .stride=1024,.capacity=1024u*512u,
                    .width=((vdc->ports.registers[0x0b]&0x7fu)+1u)*8u,
                    .height=(vdc->ports.registers[0x0d]&0x1ffu)+1u};
                assert(theron_v1_native_boot_bridge_scanout_begin(bridge,&scanout));
                assert(!theron_v1_native_boot_bridge_scanout_finish(bridge));
                scan_active=true;
            }

        } else if (r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_BOUNDARY) {
            fprintf(stderr,"bridge error=%d pc=%04x steps=%u\n",r,stage->runtime.host.cpu.pc,steps);
            abort();
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(handshake_seen && handshake_return_seen && command_written);
    assert(stage->runtime.host.cpu.x==1 && drive.db==ram[0x24c] && drive.db==8);
    assert(!mouse_mode || mouse_checked);
    assert(!theron_v1_native_boot_bridge_enable_game_sources(bridge,t2,n2,argv[2]));
    if (r!=THERON_BOOT_BRIDGE_BOUNDARY)
        fprintf(stderr,"Boot limit result=%d pc=%04x p=%02x sp=%02x counter=%02x/%02x steps=%u frames=%u\n",
            r,stage->runtime.host.cpu.pc,stage->runtime.host.cpu.p,stage->runtime.host.cpu.sp,
            ram[0x241],ram[0x249],steps,frames);
    assert(r==THERON_BOOT_BRIDGE_BOUNDARY && !theron_v1_native_boot_bridge_vector(bridge));
    if (stage->runtime.host.cpu.pc!=0xe985 || stage->runtime.host.cpu.sp!=0xf6)
        fprintf(stderr,"Unexpected boot boundary pc=%04x sp=%02x steps=%u\n",
            stage->runtime.host.cpu.pc,stage->runtime.host.cpu.sp,steps);
    assert(stage->runtime.host.cpu.pc==0xe985 && stage->runtime.host.cpu.sp==0xf6);
    assert(ram[0xfb]==0x80 && ram[0xf8]==0 && ram[0xfc]==2);
    assert(ram[0x24c]==8 && ram[0x24d]==ram[0xfc] &&
        ram[0x24e]==ram[0xfd] && ram[0x24f]==ram[0xfe]);
    for (unsigned i=0x251;i<=0x255;i++) assert(ram[i]==0);
    for (unsigned i=2;i<5;i++) assert(ram[0x260+i]==ram[0xf8+i]);
    assert(ram[0x267]==ram[0xff] && ram[0xfc]==2 && ram[0xff]==1);
    assert(ram[0x280]==0x19 && ram[0x250]==0x19 && ram[0xf9]==0xc8);
    assert(ram[0x1f7]==0x50 && ram[0x1f8]==0xec);
    assert(ram[0x1f9]==0xe2 && ram[0x1fa]==0x81);
    assert(ram[0x1fb]==0x11 && ram[0x1fc]==0x80);
    assert(ram[0x1fd]==0x13 && ram[0x1fe]==0x40);
    assert(!memcmp(ram+0x780,cd+28u*8192u+0x257u,32));
    assert(ram[0x780]==ram[0x700] && ram[0x781]==ram[0x701]);
    for (unsigned i=0x7a0;i<0x800;i++) assert(ram[i]==0);
    assert(ram[0]==0 && ram[1]==0x28 && ram[2]==0 && ram[3]==0);
    assert(ram[0x244]==0 && ram[0x245]==0x20 && ram[0x246]==0x1e);
    assert((ram[0xf4]&0x18u)==0);
    assert(ram[0x243]==0x10 && (uint8_t)vdc->ports.registers[15]==0x10);
    assert((uint8_t)(vdc->ports.registers[5]>>8u)==ram[0xf4]);
    assert((ram[0xf3]&0xc4u)==0 && ((uint8_t)vdc->ports.registers[5]&0x3fu)==ram[0xf3]);
    assert((uint8_t)vdc->ports.registers[9]==ram[0x242]);
    assert(psg_balance_writes && psg_balance==0 && frames>0);
    assert(backup[0]=='H' && backup[1]=='U' && backup[2]=='B' && backup[3]=='M');
    fprintf(stderr,"Native boot bridge reached $E985 after %u steps and %u frames\n",steps,frames);
    theron_v1_native_boot_bridge_close(bridge);
    assert(!drive.cdda && !power->adpcm_bus.cdda);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(power); free(vdc); free(ram); free(cd); free(profile);
    }
    free(t2); free(t19);
    return 0;
}
