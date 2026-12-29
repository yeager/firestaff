#include "theron_v1_host_physical_pad.h"
#include "theron_v1_native_game_abi_power.h"
#include "theron_v1_native_game_timed.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_native_boot_bridge.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_native_boot_pointer.h"
#include "theron_v1_startup_transfer.h"
#include "theron_v1_native_game_entry_io.h"
#include "theron_v1_syscard_cd_exec.h"
#include "theron_v1_boot.h"
#include "theron_v1_track02.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Exercise the source's absent-interface branch independently of the
 * real CD boot path. Restore the live I/O owner after the probe. */
static TheronColdBusReadOther saved_read;
static TheronColdBusWriteOther saved_write;
static void *saved_context;
static bool absent_read(void *context,uint32_t address,uint8_t *value)
{
    (void)context;
    if (address==0x1ff8c5u || address==0x1ff8c1u) { *value=0; return true; }
    return saved_read && saved_read(saved_context,address,value);
}
static bool absent_write(void *context,uint32_t address,uint8_t value)
{
    (void)context;
    return saved_write && saved_write(saved_context,address,value);
}

/* Count only the live instruction under test on a copied bus. */
static bool probe_wait_write(void *context,uint32_t address,uint8_t value)
{
    unsigned *count=context;
    (void)value;
    if (address!=0x1fe002u && address!=0x1fe003u &&
        address!=0x1fe404u && address!=0x1fe405u) return false;
    ++*count;
    return true;
}

/* Probe a live instruction without issuing a second VDC transaction. */
static bool probe_vdc_read(void *context,uint32_t address,uint8_t *value)
{
    (void)context;
    if (address!=0x1fe002u && address!=0x1fe003u) return false;
    *value=0;
    return true;
}
static bool probe_vdc_write(void *context,uint32_t address,uint8_t value)
{
    (void)context; (void)value;
    return address==0x1fe000u || address==0x1fe002u || address==0x1fe003u;
}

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
static TheronV1CdToc read_clonecd_toc(const char *path)
{
    FILE *f=fopen(path,"rb"); assert(f);
    TheronV1CdToc toc={0}; char line[256]; int point=-1,control=-1,entry=0;
    while (fgets(line,sizeof line,f)) {
        if (!strncmp(line,"[Entry ",7)) { ++entry; point=control=-1; }
        else if (!strncmp(line,"Point=",6)) point=(int)strtol(line+6,NULL,0);
        else if (!strncmp(line,"Control=",8)) control=(int)strtol(line+8,NULL,0);
        else if (!strncmp(line,"PLBA=",5) && entry) {
            uint32_t lba=(uint32_t)strtoul(line+5,NULL,0);
            if (point==0xa2) toc.leadout=lba;
            else if (point>=1 && point<=19) {
                assert(control>=0); toc.tracks[point-1]=(TheronV1CdTocTrack){
                    (uint8_t)point,(uint8_t)control,lba}; ++toc.count;
            }
        }
    }
    fclose(f); return toc;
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
    /* The original CloneCD leadout includes the final 150 sectors absent
     * from the CUE test layout. Use the actual authenticated disc TOC when
     * binding its audio, and verify the shared track starts first. */
    const char *clonecd=getenv("FIRESTAFF_THERON_US_CCD");
    if (clonecd && !strcmp(argv[2],THERON_TRACK02_MD5_US_BIN)) {
        TheronV1CdToc actual=read_clonecd_toc(clonecd);
        assert(actual.count==toc.count);
        for (unsigned i=0;i<toc.count;i++)
            assert(actual.tracks[i].number==toc.tracks[i].number &&
                actual.tracks[i].control==toc.tracks[i].control &&
                actual.tracks[i].start_lba==toc.tracks[i].start_lba);
        toc=actual;
    }
    for (unsigned mode=0;mode<4;mode++) {
    unsigned mouse_mode=mode&1u;
    bool absent=mode>=2u;
    Theron_V1_BootProfile *profile=calloc(1,sizeof *profile); assert(profile);
    TheronV1JpFontAsset font={0};
    uint8_t *font_card=NULL;
    const char *card_path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (card_path) {
        size_t card_size=0;
        font_card=load(card_path,&card_size);
        assert(card_size==262656u);
        assert(theron_v1_jp_font_asset_bind(&font,font_card+512u+0x10000u,
            THERON_V1_JP_FONT_BYTES));
        profile->native_jp_font=&font;
    }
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
    assert(stage && stage->runtime.host.bus.jp_font==profile->native_jp_font);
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
    /* $1803 changes D1 on each physical read. The stage CD wrapper and
     * power fallback must together issue exactly one drive read. */
    {
        uint8_t before=drive.port3, first, second;
        assert(theron_v1_scene_cold_bus_read(bus,0x1803,&first));
        assert(drive.port3==(uint8_t)(before^2u));
        assert((first&2u)==(before&2u));
        assert(theron_v1_scene_cold_bus_read(bus,0x1803,&second));
        assert(drive.port3==before && ((first^second)&2u));
    }
    if (mouse_mode) {
        assert(pad->mouse_clock_context==&stage->runtime.line.master.elapsed_master);
        assert(pad->mouse.pending_x==20 && pad->mouse.pending_y==-35);
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3e);
        assert(theron_v1_scene_physical_pad_mouse_update(pad,0,0,0));
    } else {
        assert(theron_v1_host_physical_pad_publish(pad,0x91,true));
        assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port) && port==0x3e);
        assert(theron_v1_scene_cold_bus_write(bus,0x1000,1));
        assert(theron_v1_scene_cold_bus_write(bus,0x1000,3));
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
    uint16_t item_input_ptr=0, item_copy_ptr=0;
    uint8_t before_plane[3]={0};
    bool plane_seen=false, vdc_row_seen=false;
    unsigned wait_seen=0;
    unsigned vdc_wait_seen=0;
    TheronV1ColdCpu before_vdc_cpu={0};
    uint8_t before_vdc_vram[THERON_V1_VDC_VRAM_BYTES];
    unsigned before_vdc_selected=0;
    uint16_t before_vdc_address=0;
    bool item_copy_seen=false;
    bool row_branch_checked=false;
    uint8_t item_stack[6]={0};
    bool item_input_seen=false;
    bool checkpoint_seen=false, ram_call_seen=false, helper_seen=false;
    bool directory_seen=false, directory_helper_seen=false, response_seen=false, status_seen=false, return_seen=false;
    bool probe_present=false, probe_absent=false, probe_io_swapped=false;
    TheronV1BootBridgeResult r=THERON_BOOT_BRIDGE_STEP;
    while (steps++<20000000 && r!=THERON_BOOT_BRIDGE_BOUNDARY &&
        (absent || stage->runtime.host.cpu.pc!=0x8024) &&
        stage->runtime.host.cpu.pc!=(jp ? 0x56ce : 0x5654)) {
        uint16_t pc=stage->runtime.host.cpu.pc;
        if (absent && pc==0x8021 && !probe_io_swapped) {
            saved_read=bus->storage.read_other; saved_write=bus->storage.write_other;
            saved_context=bus->storage.other_context;
            bus->storage.read_other=absent_read; bus->storage.write_other=absent_write;
            bus->storage.other_context=NULL; probe_io_swapped=true;
        }
        if (pc==0xfea0) probe_present=true;
        if (pc==0xfebf) probe_absent=true;
        if (pc==0x8302 && probe_io_swapped) {
            bus->storage.read_other=saved_read; bus->storage.write_other=saved_write;
            bus->storage.other_context=saved_context; probe_io_swapped=false;
        }
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (jp && !row_branch_checked && stage->runtime.host.cpu.pc==0x5351) {
            /* Exercise the taken branch with a copy of the live CPU and
             * the actual caller stack. The branch does not write memory. */
            TheronV1ColdCpu c=stage->runtime.host.cpu;
            unsigned cycles=0;
            c.p&=(uint8_t)~0x80u;
            assert(theron_v1_native_loaded_entry_step(bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==0x533e && cycles==4);
            row_branch_checked=true;
        }
        /* VDC LDA/STA absolute instructions incur one HuC6280 I/O
         * steal. The ST0/ST1/ST2 instructions in the same loop do not. */
        const uint16_t wait_pc[]={jp ? 0x5483 : 0x5409,
            jp ? 0x5489 : 0x540f, jp ? 0x53b8 : 0x533e,
            jp ? 0x53bd : 0x5343, jp ? 0x53db : 0x5361,
            jp ? 0x53e1 : 0x5367};
        for (unsigned wi=0;wi<sizeof wait_pc/sizeof wait_pc[0];wi++) {
            if (stage->runtime.host.cpu.pc!=wait_pc[wi] || (vdc_wait_seen & (1u<<wi))) continue;
            TheronV1SceneColdMappedBus probe=*bus;
            TheronV1ColdCpu c=stage->runtime.host.cpu;
            unsigned cycles=0;
            probe.storage.read_other=probe_vdc_read;
            probe.storage.write_other=probe_vdc_write;
            probe.storage.other_context=NULL;
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==(uint16_t)(wait_pc[wi]+3u) && cycles==6);
            vdc_wait_seen|=1u<<wi;
        }
        /* Probe VDC address stores and the VCE palette TIA without
         * changing live RAM, device state or memory validity. */
        uint16_t tia_wait_pc=stage->runtime.host.cpu.pc;
        unsigned wait_bit=tia_wait_pc==(jp ? 0x549c : 0x5422) ? 1u :
            tia_wait_pc==(jp ? 0x54a1 : 0x5427) ? 2u :
            tia_wait_pc==(jp ? 0x5e87 : 0x5e57) ? 4u : 0u;
        if (wait_bit && !(wait_seen & wait_bit)) {
            TheronV1SceneColdMappedBus probe=*bus;
            TheronV1ColdCpu c=stage->runtime.host.cpu;
            uint8_t probe_ram[THERON_COLD_BUS_MAIN_BYTES];
            TheronV1ColdMemoryValidity validity;
            unsigned writes=0, cycles=0;
            memcpy(probe_ram,bus->storage.main_ram,sizeof probe_ram);
            probe.storage.main_ram=probe_ram;
            if (probe.validity) { validity=*probe.validity; probe.validity=&validity; }
            probe.storage.write_other=probe_wait_write;
            probe.storage.other_context=&writes;
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles==(wait_bit==4u ? 465u : 6u));
            assert(writes==(wait_bit==4u ? 64u : 1u));
            wait_seen|=wait_bit;
        }
        if (!vdc_row_seen && stage->runtime.host.cpu.pc==(jp ? 0x53b2 : 0x5338)) {
            vdc_row_seen=true; before_vdc_cpu=stage->runtime.host.cpu;
            memcpy(before_vdc_vram,vdc->vram,sizeof before_vdc_vram);
            before_vdc_selected=vdc->ports.selected; before_vdc_address=vdc->ports.registers[1];
        }
        if (!plane_seen && stage->runtime.host.cpu.pc==(jp ? 0x537c : 0x5302)) {
            plane_seen=true;
            /* Probe the authentic plane loop on private RAM. SXY exchanges
             * X/Y without flags, then the two INX instructions advance X.
             * The live source determines both the branch and operands. */
            TheronV1SceneColdMappedBus probe=*bus;
            TheronV1ColdCpu c=stage->runtime.host.cpu;
            uint8_t *main_copy=malloc(probe.storage.main_size);
            uint8_t *cd_copy=malloc(probe.storage.cd_size);
            uint8_t *backup_copy=malloc(probe.storage.backup_size);
            TheronV1ColdMemoryValidity validity;
            assert(main_copy && cd_copy && backup_copy);
            memcpy(main_copy,probe.storage.main_ram,probe.storage.main_size);
            memcpy(cd_copy,probe.storage.cd_ram,probe.storage.cd_size);
            memcpy(backup_copy,probe.storage.backup_ram,probe.storage.backup_size);
            probe.storage.main_ram=main_copy; probe.storage.cd_ram=cd_copy;
            probe.storage.backup_ram=backup_copy;
            if (probe.validity) { validity=*probe.validity; probe.validity=&validity; }
            uint16_t swap_pc=(uint16_t)((jp ? 0x537c : 0x5302)+43u);
            uint8_t op=0;
            assert(theron_v1_scene_cold_bus_read(&probe,swap_pc,&op) && op==0x02);
            assert(theron_v1_scene_cold_bus_read(&probe,(uint16_t)(swap_pc+1),&op) && op==0xe8);
            assert(theron_v1_scene_cold_bus_read(&probe,(uint16_t)(swap_pc+2),&op) && op==0xe8);
            for (unsigned j=0;j<1000 && c.pc!=swap_pc;j++) {
                unsigned cycles=0;
                assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(cycles);
            }
            assert(c.pc==swap_pc);
            uint8_t x=c.x,y=c.y,p=c.p;
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==swap_pc+1 && c.x==y && c.y==x && c.p==p && cycles==3);
            for (unsigned j=1;j<=2;j++) {
                uint8_t old_x=c.x;
                assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(c.pc==swap_pc+1+j && c.x==(uint8_t)(old_x+1) && c.y==x && cycles==2);
                assert((c.p&0x82u)==((c.x==0 ? 2u : 0u)|(c.x&0x80u)));
            }
            /* The source uses ORA ($04),Y on the plain path and AND
             * ($04),Y after EOR #$FF on the masked path. Check both
             * against the actual live indirect operand and resulting flags. */
            unsigned logic_seen=0;
            uint16_t base=jp ? 0x537c : 0x5302;
            for (unsigned j=0;j<10000 && logic_seen!=3u;j++) {
                unsigned off=(uint16_t)(c.pc-base);
                if (off==31u || off==39u) {
                    unsigned bit=off==31u ? 1u : 2u;
                    uint8_t opcode,operand,lo,hi,value;
                    assert(theron_v1_scene_cold_bus_read(&probe,c.pc,&opcode));
                    assert(theron_v1_scene_cold_bus_read(&probe,(uint16_t)(c.pc+1),&operand));
                    assert(opcode==(off==31u ? 0x11 : 0x31) && operand==4);
                    assert(theron_v1_scene_cold_bus_read(&probe,0x2004,&lo));
                    assert(theron_v1_scene_cold_bus_read(&probe,0x2005,&hi));
                    assert(theron_v1_scene_cold_bus_read(&probe,
                        (uint16_t)((lo|((uint16_t)hi<<8))+c.y),&value));
                    uint8_t expected=off==31u ? (uint8_t)(c.a|value) : (uint8_t)(c.a&value);
                    uint8_t flags=(uint8_t)((c.p&~0x82u)|(expected&0x80u)|(expected==0 ? 2u : 0u));
                    assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
                    assert(c.pc==base+off+2 && c.a==expected && c.p==flags && cycles==7);
                    logic_seen|=bit;
                } else {
                    assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
                }
            }
            assert(logic_seen==3u);
            /* PLA restores the plane mask, DEC updates N/Z for BNE. */
            for (unsigned j=0;j<1000 && c.pc!=base+46u;j++) {
                assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            }
            assert(c.pc==base+46u);
            uint8_t saved,flags;
            assert(theron_v1_scene_cold_bus_read(&probe,(uint16_t)(0x2100u|(uint8_t)(c.sp+1u)),&saved));
            uint8_t old_sp=c.sp;
            flags=(uint8_t)((c.p&~0x82u)|(saved&0x80u)|(saved==0 ? 2u : 0u));
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==base+47u && c.a==saved && c.sp==(uint8_t)(old_sp+1u) &&
                c.p==flags && cycles==4);
            uint8_t expected=(uint8_t)(saved-1u);
            p=(uint8_t)((c.p&~0x82u)|(expected&0x80u)|(expected==0 ? 2u : 0u));
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==base+48u && c.a==expected && c.p==p && cycles==2);
            assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(c.pc==base+((p&2u) ? 50u : 21u) && c.p==p && cycles==((p&2u) ? 2u : 4u));
            free(main_copy); free(cd_copy); free(backup_copy);
            before_plane[0]=ram[0x0e]; before_plane[1]=ram[0x0f]; before_plane[2]=ram[0x10];
        }
        if (!item_copy_seen && stage->runtime.host.cpu.pc==(jp ? 0x533e : 0x52c8)) {
            item_copy_seen=true;
            item_copy_ptr=(uint16_t)(ram[0]|((uint16_t)ram[1]<<8));
        }
        if (!item_input_seen && stage->runtime.host.cpu.pc==(jp ? 0x5685 : 0x560b)) {
            item_input_seen=true;
            memcpy(item_stack,ram+0x1e5,sizeof item_stack);
            item_input_ptr=(uint16_t)(ram[0]|((uint16_t)ram[1]<<8));
        }

        if (!checkpoint_seen && stage->runtime.host.cpu.pc==0x8012) {
            checkpoint_seen=true;
            assert(stage->runtime.host.cpu.sp==0xfc);
            assert(ram[0xf8]==ram[0x277] && ram[0xf9]==ram[0x278] &&
                ram[0xfa]==ram[0x279] && ram[0xfb]==0x22);
            assert(ram[0xfc]==2 && ram[0xff]==1);
            assert(ram[0xfd]==(jp ? 0x12 : 0x10) && ram[0xfe]==(jp ? 0x81 : 0x89));
            assert(ram[0x24c]==0xde && ram[0x24d]==2 && ram[0x24e]==0x19);
            for (unsigned i=0x24f;i<=0x255;i++) assert(ram[i]==0);
            assert(ram[0x260]==2 && ram[0x261]==0x19 && ram[0x262]==0x56 && ram[0x263]==0x22);
            assert(((uint32_t)ram[0x277]<<16 | (uint32_t)ram[0x278]<<8 | ram[0x279])==
                toc.tracks[18].start_lba);
            assert(((uint32_t)ram[0x274]<<16 | (uint32_t)ram[0x275]<<8 | ram[0x276])==
                toc.tracks[1].start_lba);
            assert(ram[0x1fb]==0x11 && ram[0x1fc]==0x80);
            assert(ram[0x1fd]==0x13 && ram[0x1fe]==0x40);
            assert(drive.command_size==10 && drive.command[0]==0xde &&
                drive.command[1]==2 && drive.command[2]==0x19);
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
        }
        if (!ram_call_seen && stage->runtime.host.cpu.pc==0x8018) {
            uint8_t opcode;
            ram_call_seen=true;
            assert(stage->runtime.host.cpu.sp==0xfc);
            assert(theron_v1_scene_cold_bus_read(bus,0x3172,&opcode) && opcode==0x44);
            assert(theron_v1_scene_cold_bus_read(bus,0x3173,&opcode) && opcode==3);
        }
        if (!helper_seen && stage->runtime.host.cpu.pc==(jp ? 0x5e57 : 0x5e27)) {
            helper_seen=true;
        }
        if (stage->runtime.host.cpu.pc==0xeb8f) directory_seen=true;
        if (directory_seen && stage->runtime.host.cpu.pc==0xeff1) directory_helper_seen=true;
        if (directory_helper_seen && stage->runtime.host.cpu.pc==0xea4d) response_seen=true;
        if (response_seen && stage->runtime.host.cpu.pc==0xe9c5) status_seen=true;
        if (status_seen && stage->runtime.host.cpu.pc==0x81e3) return_seen=true;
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
                /* SEL-high reads latch the packet. Writes only change SEL/CLR. */
                assert(theron_v1_scene_cold_bus_read(bus,0x1000,&port));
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
    if (!absent) {
        assert((r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME) && stage->runtime.host.cpu.pc==0x8024);
        assert(probe_present && !probe_absent && !probe_io_swapped);
        assert(stage->runtime.host.cpu.a==0x68 && stage->runtime.host.cpu.x==3 &&
            !(stage->runtime.host.cpu.p&1u));
        assert(ram[0x1008]==0x68);
        assert(checkpoint_seen && ram_call_seen && frames>0);
        /* Execute the real $82C1 work-area initialization and return to
         * $8027. The overlapping TII propagates $FF through $30A2. */
        uint8_t caller_sp=stage->runtime.host.cpu.sp;
        unsigned work_steps=0;
        while (stage->runtime.host.cpu.pc!=0x8027 && work_steps++<1000) {
            r=theron_v1_native_boot_bridge_step(bridge,32);
            if (r==THERON_BOOT_BRIDGE_FRAME)
                assert(theron_v1_native_boot_bridge_next_frame(bridge));
            else assert(r==THERON_BOOT_BRIDGE_STEP);
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending)
                assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(stage->runtime.host.cpu.pc==0x8027 &&
            stage->runtime.host.cpu.sp==caller_sp && stage->runtime.host.cpu.x==0x14 &&
            stage->runtime.host.cpu.a==0x68);
        assert(ram[0x107a]==0 && ram[0x1009]==0x68 && ram[0x100a]==0x68);
        for (unsigned i=0x107b;i<=0x107f;i++) assert(ram[i]==0x7f);
        for (unsigned i=0x108f;i<=0x10a2;i++) assert(ram[i]==0xff);
        for (unsigned i=0;i<0x14;i++) assert(ram[0x10a3+i]==i);
        /* The loaded continuation restores its banks and calls $40B7. */
        work_steps=0;
        while (stage->runtime.host.cpu.pc!=0x40b7 && work_steps++<1000) {
            if (stage->runtime.host.cpu.pc==0x4014) {
                uint8_t top=0;
                assert(theron_v1_scene_cold_bus_read(bus,
                    (uint16_t)(0x2100u|(uint8_t)(stage->runtime.host.cpu.sp+1u)),&top));
                assert(top==0x84);
            }
            r=theron_v1_native_boot_bridge_step(bridge,32);
            if (r==THERON_BOOT_BRIDGE_FRAME)
                assert(theron_v1_native_boot_bridge_next_frame(bridge));
            else {
                if (r!=THERON_BOOT_BRIDGE_STEP)
                    fprintf(stderr,"handoff result=%d pc=%04x p=%02x sp=%02x step=%u\n",
                        r,stage->runtime.host.cpu.pc,stage->runtime.host.cpu.p,
                        stage->runtime.host.cpu.sp,work_steps);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
            while (audio.pending)
                assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
        }
        assert(stage->runtime.host.cpu.pc==0x40b7 &&
            stage->runtime.host.cpu.sp==(uint8_t)(caller_sp+1u) &&
            bus->mpr[5]==0x85 && bus->mpr[6]==0x86);
        static const uint16_t pcs[]={0x40b7,0x40b9,0x4814,0x4816,0x4818,
            0x481a,0x481c,0x481d,0x481f,0x4821,0x4823,0x4825,0x4826,
            0x4827,0x4829,0x482b,0x482c,0x482e,0x4830,0x4832,0x4834,
            0x4836,0x4838,0x483a,0x483c,0x483e};
        TheronV1ColdCpu *cpu=&stage->runtime.host.cpu;
        for (unsigned i=0;i<sizeof pcs/sizeof pcs[0];i++) {
            unsigned cycles=0;
            assert(cpu->pc==pcs[i]);
            if (!theron_v1_native_boot_pointer_step(bus,cpu,&cycles)) {
                fprintf(stderr,"pointer rejected PC %04x, SP %02x\n",cpu->pc,cpu->sp);
                abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==0x383e && cpu->sp==0xf9 && cpu->a==1 &&
            cpu->x==3 && cpu->y==2 && (cpu->p&0xcfu)==0);
        static const uint8_t stack[]={0x40,0x48,0xbb,0x40,0x1d,0x40};
        for (unsigned i=0;i<sizeof stack;i++) assert(ram[0x1fa+i]==stack[i]);
        assert(ram[0]==0xd3 && ram[1]==0x37 && ram[2]==0);
        assert(ram[0x20]==0 && ram[0x21]==0x28 && ram[0x22]==0 &&
            ram[0x23]==3 && ram[0x24]==0xff && ram[0x25]==1 && ram[0x1e]==1);
        for (unsigned n=0;n<100 && cpu->pc!=0x4841;n++) {
            unsigned cycles=0;
            TheronV1StartupTransferResult result=theron_v1_startup_transfer_step(bus,cpu,&cycles);
            assert(result!=THERON_STARTUP_TRANSFER_INVALID);
            if (result==THERON_STARTUP_TRANSFER_CD) {
                /* The CD service has its own integration tests. Return
                 * successfully from its actual JSR frame for this unit test. */
                uint8_t lo,hi;
                ++cpu->sp; assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&lo));
                ++cpu->sp; assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x2100u|cpu->sp),&hi));
                cpu->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); cpu->a=0;
            }
        }
        assert(cpu->pc==0x4841);
        for (unsigned n=0;n<200 && cpu->pc!=0x40cf;n++) {
            unsigned cycles=0; uint16_t pc=cpu->pc;
            if (pc==0x3114) {
                uint8_t opcode;
                assert(theron_v1_scene_cold_bus_read(bus,pc,&opcode));
                assert(theron_v1_scene_cold_bus_write(bus,pc,(uint8_t)(opcode^1u)));
                TheronV1ColdCpu copy=*cpu;
                assert(!theron_v1_native_boot_return_step(bus,&copy,&cycles));
                assert(theron_v1_scene_cold_bus_write(bus,pc,opcode));
            }
            if (!theron_v1_native_boot_return_step(bus,cpu,&cycles)) {
                fprintf(stderr,"boot return rejected %04x sp=%02x\n",pc,cpu->sp); abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==0x40cf && cpu->sp==0xfd && bus->mpr[2]==0x80 &&
            bus->mpr[3]==0x81 && bus->mpr[4]==0x69 && bus->mpr[5]==0x6a && bus->mpr[6]==0x6b);
        assert(ram[0x1c]==0 && ram[0x1d]==0x60);
        for (unsigned n=0;n<300 && cpu->pc!=0x40d2;n++) {
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"joy rejected pc=%04x sp=%02x\n",cpu->pc,cpu->sp); abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==0x40d2 && cpu->sp==0xfd);
        TheronV1ColdCpu after_joy=*cpu;
        for (unsigned branch=0;branch<2;branch++) {
            *cpu=after_joy;
            assert(theron_v1_scene_cold_bus_write(bus,0x2228,branch ? 0x0c : 0));
            unsigned nops=0;
            for (unsigned n=0;n<20 && theron_v1_native_joy_dispatch_owns(cpu->pc);n++) {
                if (cpu->pc>=0x40d9 && cpu->pc<=0x40db) ++nops;
                unsigned cycles=0;
                if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                    fprintf(stderr,"stage dispatch rejected pc=%04x x=%02x\n",cpu->pc,cpu->x); abort();
                }
                assert(cycles);
            }
            assert(nops==(branch ? 3u : 0u) && cpu->sp==0xfd && cpu->pc==0x41c5);
        }
        uint8_t low,high;
        assert(theron_v1_scene_cold_bus_read(bus,0x6001,&low));
        assert(theron_v1_scene_cold_bus_read(bus,0x6002,&high));
        for (unsigned n=0;n<40 && cpu->pc!=0x40cc;n++) {
            if (cpu->pc==0x41b9) {
                assert(cpu->sp==0xfb);
                assert(ram[0x1fc]==0xc6 && ram[0x1fd]==0x41);
            }
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"stage zero rejected %04x sp=%02x\n",cpu->pc,cpu->sp); abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==0x40cc && cpu->sp==0xfd);
        assert(ram[0x1c]==low && ram[0x1d]==high);
        for (unsigned n=0;n<30 && cpu->pc!=0x40cf;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu->pc==0x40cf && bus->mpr[3]==0x81 && cpu->sp==0xfd);
        for (unsigned n=0;n<300 && cpu->pc!=0x40d2;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu->pc==0x40d2 && cpu->sp==0xfd);
        uint16_t stream=(uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8));
        uint8_t index,lo,hi;
        assert(theron_v1_scene_cold_bus_read(bus,stream,&index) && index<27);
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410d+2u*index),&lo));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410e + 2u*index),&hi));
        for (unsigned n=0;n<20 && theron_v1_native_joy_dispatch_owns(cpu->pc);n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu->pc==(uint16_t)(lo|((uint16_t)hi<<8)) && cpu->sp==0xfd);
        fprintf(stderr,"stage zero next index=%u target=%04x\n",index,cpu->pc);
        assert(cpu->pc==0x41cb);
        for (unsigned n=0;n<20 && cpu->pc!=0x41cd;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu->pc==0x41cd && cpu->sp==0xfd);
        TheronV1ColdCpu comparison=*cpu;
        uint8_t original_low=ram[0x1c],original_high=ram[0x1d];
        uint16_t original=(uint16_t)(original_low|((uint16_t)original_high<<8));
        uint8_t next_low,next_high;
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(original+3u),&next_low));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(original+4u),&next_high));
        for (unsigned equal=0;equal<2;equal++) {
            *cpu=comparison;
            cpu->p=(uint8_t)((cpu->p&~2u)|(equal ? 2u : 0u));
            ram[0x1c]=original_low; ram[0x1d]=original_high;
            for (unsigned n=0;n<40 && cpu->pc!=0x40cc;n++) {
                unsigned cycles=0;
                if (cpu->pc==0x41b9) {
                    assert(cpu->sp==0xfb && ram[0x1fc]==0xd0 && ram[0x1fd]==0x41);
                }
                assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(cycles);
            }
            assert(cpu->pc==0x40cc && cpu->sp==0xfd);
            uint16_t expected=equal ? (uint16_t)(next_low|((uint16_t)next_high<<8)) :
                (uint16_t)(original+5u);
            assert((uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8))==expected);
        }
        *cpu=comparison; ram[0x1c]=original_low; ram[0x1d]=original_high;
        for (unsigned n=0;n<40 && cpu->pc!=0x40cc;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(cpu->pc==0x40cc);
        for (unsigned n=0;n<400 && cpu->pc!=0x40d2;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(cpu->pc==0x40d2);
        uint16_t stream2=(uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8));
        uint8_t idx2,l2,h2;
        assert(theron_v1_scene_cold_bus_read(bus,stream2,&idx2) && idx2<27);
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410du+2u*idx2),&l2));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410f + 2u*idx2 - 1u),&h2));
        for (unsigned n=0;n<20 && theron_v1_native_joy_dispatch_owns(cpu->pc);n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(cpu->pc==(uint16_t)(l2|((uint16_t)h2<<8)) && cpu->sp==0xfd);
        fprintf(stderr,"stage one next index=%u target=%04x\n",idx2,cpu->pc);
        assert(cpu->pc==0x4319);
        uint16_t oldptr=(uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8));
        uint8_t calllo,callhi;
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(oldptr+1u),&calllo));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(oldptr+2u),&callhi));
        for (unsigned n=0;n<40 && (theron_v1_native_stage_call_owns(cpu->pc) || (cpu->pc>=0x41b9u && cpu->pc<=0x41c4u));n++) {
            if (cpu->pc==0x41b9)
                assert(cpu->sp==0xf9 && ram[0x1fa]==0x21 && ram[0x1fb]==0x43);
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"stage call rejected %04x sp=%02x\n",cpu->pc,cpu->sp); abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==(uint16_t)(calllo|((uint16_t)callhi<<8)) && cpu->sp==0xf9);
        assert(ram[0x1fa]==0x2a && ram[0x1fb]==0x43 &&
            ram[0x1fc]==(uint8_t)(oldptr>>8) && ram[0x1fd]==(uint8_t)oldptr);
        uint8_t first;
        assert(theron_v1_scene_cold_bus_read(bus,cpu->pc,&first));
        fprintf(stderr,"stage call target=%04x opcode=%02x\n",cpu->pc,first);
        assert(cpu->pc==0x6138);
        for (unsigned n=0;n<40 && cpu->pc!=0x40cc;n++) {
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"stage install rejected %04x sp=%02x\n",cpu->pc,cpu->sp); abort();
            }
            assert(cycles);
        }
        assert(cpu->pc==0x40cc && cpu->sp==0xfd);
        assert(ram[0x1c]==(uint8_t)(oldptr+3u) &&
            ram[0x1d]==(uint8_t)((oldptr+3u)>>8));
        uint8_t retry[3];
        for (unsigned i=0;i<3;i++)
            assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x40d9u+i),&retry[i]));
        assert(retry[0]==0x4c && retry[1]==0x48 && retry[2]==0x61);
        for (unsigned n=0;n<400 && cpu->pc!=0x40d7;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
        }
        assert(cpu->pc==0x40d7);
        TheronV1ColdCpu at_branch=*cpu;
        for (unsigned zero=0;zero<2;zero++) {
            *cpu=at_branch; cpu->p=(uint8_t)((cpu->p&~2u)|(zero ? 2u : 0u));
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cpu->pc==(zero ? 0x40dc : 0x40d9));
            if (!zero) {
                assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(cpu->pc==0x6148 && cpu->sp==0xfd);
                for (unsigned n=0;n<40 && cpu->pc!=0x40dc;n++) {
                    if (cpu->pc==0x614e) assert(cpu->p&4u);
                    unsigned cycles=0;
                    if (theron_v1_native_loaded_entry_step(bus,cpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                        fprintf(stderr,"stage restart rejected %04x sp=%02x\n",cpu->pc,cpu->sp); abort();
                    }
                    assert(cycles);
                }
                assert(cpu->pc==0x40dc && cpu->sp==0xff && !(cpu->p&4u));
                assert(ram[0x1c]==0x40 && ram[0x1d]==0x60);
                for (unsigned i=0;i<3;i++) {
                    uint8_t op;
                    assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x40d9u+i),&op) && op==0xea);
                }
                uint8_t idx,lo,hi;
                assert(theron_v1_scene_cold_bus_read(bus,0x6040,&idx) && idx<27);
                assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410du+2u*idx),&lo));
                assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x410e + 2u*idx),&hi));
                for (unsigned n=0;n<10 && theron_v1_native_joy_dispatch_owns(cpu->pc);n++) {
                    unsigned cycles=0;
                    assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
                }
                assert(cpu->pc==(uint16_t)(lo|((uint16_t)hi<<8)) && cpu->sp==0xff);
                fprintf(stderr,"restart dispatch index=%u target=%04x\n",idx,cpu->pc);
            }
        }
        /* The first indirect stage call can enter the clear helper directly.
         * Its real trampoline saves the prior pointer below the return. */
        ram[0x1fa]=0x2a; ram[0x1fb]=0x43;
        ram[0x1fc]=(uint8_t)(oldptr>>8); ram[0x1fd]=(uint8_t)oldptr;
        ram[0x1fe]=0x1d; ram[0x1ff]=0x40;
        *cpu=(TheronV1ColdCpu){.pc=0x6109,.sp=0xf9,.p=0x80};
        for (unsigned n=0;n<10 && cpu->pc!=0x432b;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,cpu,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(cpu->pc==0x432b && cpu->sp==0xfb);
        for (unsigned i=0;i<3;i++) {
            uint8_t op;
            assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x40d9u+i),&op) && op==0xea);
        }
        /* Exercise the tile stage against the live stream and work RAM
         * at this root-stack checkpoint. The full interactive run selects
         * $4916 instead. */
        TheronV1ColdCpu tile=*cpu;
        tile.pc=0x4214; tile.y=0; tile.sp=0xff;
        uint8_t parameter,work;
        uint16_t tile_stream=(uint16_t)(ram[0x1c]|((uint16_t)ram[0x1d]<<8));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(tile_stream+1u),&parameter));
        assert(theron_v1_scene_cold_bus_read(bus,0x3008,&work));
        for (unsigned n=0;n<20 && tile.pc!=0x4f5e;n++) {
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,&tile,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"tile test rejected %04x sp=%02x p=%02x\n",tile.pc,tile.sp,tile.p); abort();
            }
            assert(cycles);
        }
        uint8_t a,bv,cval;
        assert(tile.pc==0x4f5e && tile.sp==0xfb && tile.a==2);
        assert(theron_v1_scene_cold_bus_read(bus,0x4ec1,&a) && a==parameter);
        assert(theron_v1_scene_cold_bus_read(bus,0x4d7b,&bv) && bv==parameter);
        assert(theron_v1_scene_cold_bus_read(bus,0x3009,&cval) &&
            cval==(uint8_t)(4u*parameter+work));
        /* Run the real stage trampoline against the loaded game RAM. */
        TheronV1ColdCpu far=*cpu;
        far.pc=0x464f; far.sp=0xff;
        uint8_t prior[8],base;
        memcpy(prior,bus->mpr,sizeof prior);
        assert(theron_v1_scene_cold_bus_read(bus,0x3009,&base));
        for (unsigned n=0;n<40 && far.pc!=0x4875;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,&far,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(far.pc==0x4875 && far.sp==0xf6 && far.a==6 && far.x==6 && far.y==3);
        assert(bus->mpr[2]==0x82 && bus->mpr[3]==base &&
            bus->mpr[4]==(uint8_t)(base+1u) && bus->mpr[5]==(uint8_t)(base+2u) &&
            bus->mpr[6]==(uint8_t)(base+3u));
        assert(theron_v1_scene_cold_bus_read(bus,0x21f7,&a) && a==0xd4);
        assert(theron_v1_scene_cold_bus_read(bus,0x21f8,&a) && a==0x3a);
        for (unsigned j=0;j<5;j++)
            assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x21f9u+j),&a) &&
                a==prior[6u-j]);
        /* Model only the callee's RTS here to check the trampoline's
         * restoration of the actual saved mapping and caller frame. */
        far.sp=(uint8_t)(far.sp+2u); far.pc=0x3ad5;
        for (unsigned n=0;n<16 && far.pc!=0x464c;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,&far,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(far.pc==0x464c && far.sp==0xff);
        assert(!memcmp(prior,bus->mpr,sizeof prior));
        puts("PASS: authentic stage far-call trampoline");
        TheronV1ColdCpu taskcpu=*cpu;
        taskcpu.pc=0x4615; taskcpu.sp=0xff;
        uint8_t before;
        assert(theron_v1_scene_cold_bus_read(bus,0x205a,&before));
        for (unsigned n=0;n<100 && taskcpu.pc!=0x461a;n++) {
            unsigned cycles=0;
            if (theron_v1_native_loaded_entry_step(bus,&taskcpu,&cycles)!=THERON_LOADED_ENTRY_STEP) {
                fprintf(stderr,"stage taskcpu rejected %04x sp=%02x\n",taskcpu.pc,taskcpu.sp); abort();
            }
            assert(cycles);
        }
        assert(taskcpu.pc==0x461a && taskcpu.sp==0xff && !memcmp(prior,bus->mpr,sizeof prior));
        assert(theron_v1_scene_cold_bus_read(bus,0x205a,&a) && a==0);
        bus->mpr[2]=0x82;
        assert(theron_v1_scene_cold_bus_read(bus,0x4def,&a) && a==0);
        for (unsigned j=0;j<255;j++)
            assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x4df0u+j),&a) && a==0);
        bus->mpr[2]=prior[2];
        (void)before;
        puts("PASS: authentic stage banked work initialization");
        {
        TheronV1ColdCpu flags=*cpu;
        flags.pc=0x4973; flags.sp=0xff; flags.y=0;
        uint8_t slo,shi,first,second,third;
        assert(theron_v1_scene_cold_bus_read(bus,0x201c,&slo));
        assert(theron_v1_scene_cold_bus_read(bus,0x201d,&shi));
        uint16_t stream=(uint16_t)(slo|((uint16_t)shi<<8));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(stream+1u),&first));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(stream+2u),&second));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(stream+3u),&third));
        for (unsigned n=0;n<20 && flags.pc!=0x40fd;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,&flags,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(flags.pc==0x40fd && flags.sp==0xff);
        assert(theron_v1_scene_cold_bus_read(bus,0x27c7,&a) && a==(first ? 0 : 0xff));
        if (!first) {
            assert(theron_v1_scene_cold_bus_read(bus,0x27c2,&a) && a==second);
            assert(theron_v1_scene_cold_bus_read(bus,0x27c3,&a) && a==third);
            assert(theron_v1_scene_cold_bus_read(bus,0x27c6,&a) && a==0);
        }
        puts("PASS: authentic bank-$80 stage stream flags");
        }


        /* The nested dispatcher first maps the SysCard-selected bank. */
        TheronV1ColdCpu scan=*cpu;
        scan.pc=0x40cc; scan.sp=0xff;
        for (unsigned n=0;n<8 && scan.pc!=0x40cf;n++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,&scan,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(scan.pc==0x40cf && scan.sp==0xff && scan.a==0x81 && bus->mpr[3]==0x81);
        memcpy(bus->mpr,prior,sizeof prior);
        puts("PASS: authentic stage scan bank setup");
        puts("PASS: authentic tile-stage parameter and transfer call");
        puts("PASS: authentic stage install and live joy retry jump");
        puts("PASS: authentic stage call trampoline");
        puts("PASS: authentic stage one branches and next dispatch");
        puts("PASS: authentic stage zero and next joy scan");
        goto cleanup_case;
    }
    assert(probe_absent && !probe_present && !probe_io_swapped);
    assert(directory_seen && directory_helper_seen && response_seen && status_seen && return_seen);
    assert(!mouse_mode || mouse_checked);
    assert(!theron_v1_native_boot_bridge_enable_game_sources(bridge,t2,n2,argv[2]));
    if (r!=THERON_BOOT_BRIDGE_BOUNDARY)
        fprintf(stderr,"Boot limit result=%d pc=%04x p=%02x sp=%02x counter=%02x/%02x steps=%u frames=%u\n",
            r,stage->runtime.host.cpu.pc,stage->runtime.host.cpu.p,stage->runtime.host.cpu.sp,
            ram[0x241],ram[0x249],steps,frames);
    assert(r==THERON_BOOT_BRIDGE_STEP && stage->runtime.host.cpu.pc==(jp ? 0x56ce : 0x5654));
    assert(checkpoint_seen && ram_call_seen && stage->runtime.host.bus.mpr[2]==0x80);
    assert(stage->runtime.host.cpu.sp==0xea && (stage->runtime.host.cpu.p&4u) &&
        ram[0x1f9]==0x26 && ram[0x1fa]==0x83);
    assert(helper_seen && vce.address==0x100);
    for (unsigned i=0;i<32;i++) {
        unsigned off=(jp ? 0x1e8fu : 0x1e5fu)+2u*i;
        assert(vce.colors[0xe0u+i]==(uint16_t)(cd[24u*8192u+off] |
            ((uint16_t)(cd[24u*8192u+off+1u]&1u)<<8)));
    }
    assert(ram[0x1fb]==0x23 && ram[0x1fc]==0x80 &&
        ram[0x1fd]==0x13 && ram[0x1fe]==0x40);
    uint8_t lo, hi;
    assert(item_input_seen);
    uint16_t ptr=item_input_ptr;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,ptr,&lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(ptr+1u),&hi));
    uint8_t baselo, basehi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fd9,&baselo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fda,&basehi));
    uint16_t expected=(uint16_t)((lo | ((uint16_t)hi<<8)) + (baselo | ((uint16_t)basehi<<8)));
    uint8_t wordlo, wordhi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,expected,&wordlo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(expected+1u),&wordhi));
    uint16_t value=(uint16_t)((wordlo|((uint16_t)wordhi<<8))+(baselo|((uint16_t)basehi<<8)));
    expected=(uint16_t)(expected+2u);
    assert(ram[0x0a]==(uint8_t)expected && ram[0x0b]==(uint8_t)(expected>>8));
    assert(ram[0x0c]==(uint8_t)value && ram[0x0d]==(uint8_t)(value>>8));
    assert(ram[0x18]==(uint8_t)value && ram[0x19]==(uint8_t)(value>>8));
    assert(ram[0x1f7]==(uint8_t)(expected>>8) && ram[0x1f8]==(uint8_t)expected);
    assert(ram[0x1f3]==(uint8_t)(value>>8) && ram[0x1f4]==(uint8_t)value);
    uint16_t jsr_ret=jp ? 0x575a : 0x56e0;
    assert(ram[0x1f5]==(uint8_t)jsr_ret && ram[0x1f6]==(uint8_t)(jsr_ret>>8));
    uint8_t opcode,jlo,jhi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,value,&opcode) && opcode);
    uint8_t index=(uint8_t)(opcode<<1);
    uint16_t table=jp ? 0x5810 : 0x5796;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(table+index),&jlo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(table+index+1u),&jhi));
    uint16_t handler=(uint16_t)(jlo|((uint16_t)jhi<<8));
    assert(handler==(jp ? 0x5915 : 0x589b) && stage->runtime.host.cpu.pc==(jp ? 0x56ce : 0x5654));
    uint8_t count, saved_x;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fb8,&count));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f8e,&saved_x));
    uint8_t loop_x;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f8d,&loop_x));
    uint16_t loop_ret=jp ? 0x546b : 0x53f1;
    uint16_t vrr_ret=jp ? 0x5496 : 0x541c;
    uint16_t vdc_jsr_ret=jp ? 0x5518 : 0x549e;
    assert(item_stack[0]==(uint8_t)vdc_jsr_ret && item_stack[1]==(uint8_t)(vdc_jsr_ret>>8));
    assert(wait_seen==7u);
    assert((vdc_wait_seen & 0x3fu)==0x3fu);
    assert(plane_seen && vdc_row_seen && before_vdc_cpu.x==0xff && before_vdc_cpu.a==0 &&
        ram[0x1eb]==(uint8_t)(jp ? 0x5598 : 0x551e) &&
        ram[0x1ec]==(uint8_t)((jp ? 0x5598 : 0x551e)>>8) &&
        item_stack[2]==(uint8_t)vrr_ret && item_stack[3]==(uint8_t)(vrr_ret>>8) &&
        item_stack[4]==(uint8_t)loop_ret && item_stack[5]==(uint8_t)(loop_ret>>8));
    uint8_t add, scaled;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f8b,&add));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f8c,&scaled));
    uint16_t total=(uint16_t)(((uint16_t)scaled<<6)+add);
    unsigned words=loop_x ? loop_x : 256u, iterations=saved_x ? saved_x : 256u;
    uint16_t last=(uint16_t)(total+64u*(iterations-1u));
    uint16_t next=(uint16_t)(total+64u*iterations);
    /* MARR advances on each VRR high-byte read. The initial MARR
     * write loads the buffer without advancing the address. */
    assert(before_vdc_selected==2 && before_vdc_address==(uint16_t)(last+words) && ram[0x5a]==0);
    uint8_t published_lo,published_hi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fd5,&published_lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fd6,&published_hi));
    uint16_t published=(uint16_t)(published_lo|((uint16_t)published_hi<<8));
    uint16_t stream=(uint16_t)(published-2u*words);
    for (unsigned j=0;j<2u*words;j++) {
        uint8_t actual;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(stream+j),&actual));
        assert(actual==before_vdc_vram[((2u*(unsigned)last)+j)%THERON_V1_VDC_VRAM_BYTES]);
    }
    assert(before_plane[0]==(uint8_t)next && before_plane[1]==(uint8_t)(next>>8));
    uint16_t geometry=(uint16_t)(published+0x20u);
    assert(ram[4]==(uint8_t)geometry && ram[5]==(uint8_t)(geometry>>8));

    uint8_t bound_lo,bound_hi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f9d,&bound_lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f9e,&bound_hi));
    uint8_t live_lo,live_hi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fd7,&live_lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4fd8,&live_hi));
    assert((uint16_t)(bound_lo|((uint16_t)bound_hi<<8)) + 16u == (uint16_t)(live_lo|((uint16_t)live_hi<<8)) &&
        (uint16_t)(ram[6]|((uint16_t)ram[7]<<8))==(uint16_t)(live_lo|((uint16_t)live_hi<<8)));
    assert(ram[0x14]==0x11 && ram[0x15]==0x10 && ram[0x16]==1 && ram[0x17]==0);
    uint8_t item_index,entry_lo,entry_hi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f9f,&item_index));
    uint8_t slot=(uint8_t)((uint8_t)(item_index-1u)*2u);
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(0x4fa0u+slot),&entry_lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(0x4fa0u+(uint8_t)(slot+1u)),&entry_hi));
    assert(entry_lo==bound_lo && entry_hi==bound_hi);
    uint8_t zp_lo,zp_hi;
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f92,&zp_lo));
    assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,0x4f8a,&zp_hi));
    assert(ram[0x10]==zp_lo && ram[0x11]==zp_hi);
    uint16_t pointer=(uint16_t)((published_lo|((uint16_t)published_hi<<8))+0x11u);
    assert(ram[2]==(uint8_t)pointer && ram[3]==(uint8_t)(pointer>>8));
    assert(row_branch_checked==jp);
    assert(item_copy_seen && item_copy_ptr==(jp ? 0x56e1 : 0x5667) &&
        before_vdc_cpu.x==0xff && before_vdc_cpu.y==16 && ram[0x1e8]==0x56 && ram[0x1e9]==(uint8_t)item_copy_ptr && ram[0x1ea]==9);
    assert(ram[0x1e6]==(uint8_t)(jp ? 0x56ac : 0x5632) &&
        ram[0x1e7]==(uint8_t)((jp ? 0x56ac : 0x5632)>>8));
    for (unsigned j=0;j<8;j++) {
        uint8_t src,dst;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(item_copy_ptr+j),&src));
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(pointer+2u*j),&dst));
        assert(src==dst);
    }
    uint16_t row=(uint16_t)(item_copy_ptr+8u);
    assert(ram[0]==(uint8_t)row && ram[1]==(uint8_t)(row>>8) &&
        stage->runtime.host.cpu.a==(uint8_t)row);
    unsigned top=0x100u+((stage->runtime.host.cpu.sp+1u)&255u);
    (void)top;
    assert(stage->runtime.host.cpu.x==9 &&
        stage->runtime.host.cpu.y==32 && stage->runtime.host.cpu.a==(uint8_t)row);
    assert(vdc->ports.selected==2);
    for (unsigned j=0;j<32;j++) {
        uint8_t actual;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(geometry+j),&actual));
        assert(actual==vdc->vram[(2u*(unsigned)(bound_lo|((uint16_t)bound_hi<<8))+j)%THERON_V1_VDC_VRAM_BYTES]);
    }
    uint16_t dest=(uint16_t)(stream-6u-2u*words*(iterations-1u));
    for (unsigned j=0;j<6;j++) {
        uint8_t actual,expected_byte;
        if (j<4) assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(0x4f8bu+j),&expected_byte));
        else expected_byte=(uint8_t)(total >> (8u*(j-4u)));
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(dest+j),&actual));
        assert(actual==expected_byte);
    }
    uint16_t service=jp ? 0x594e : 0x58d4;
    uint16_t inner=jp ? 0x555b : 0x54e1;
    assert(ram[0x1ed]==(uint8_t)inner && ram[0x1ee]==(uint8_t)(inner>>8));
    assert(ram[0x1ef]==(uint8_t)(service+2u) && ram[0x1f0]==(uint8_t)((service+2u)>>8));
    assert(ram[0x1f1]==(uint8_t)(handler+3u) && ram[0x1f2]==(uint8_t)((handler+3u)>>8));
    for (unsigned j=0;j<4;j++) {
        uint8_t field;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(value+1u+j),&field));
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(0x4f8bu+j),&opcode));
        assert(opcode==field);
    }
    for (unsigned j=0;j<2;j++) {
        uint8_t field;
        uint16_t address=j ? 0x4f8a : 0x4f92;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(value+5u+j),&field));
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,address,&opcode));
        assert(opcode==field);
    }
    static const uint8_t offsets[]={0x89,0x8f,0x96,0x9a,0x9b};
    for (unsigned j=0;j<5;j++) {
        uint8_t field;
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(value+7u+j),&field));
        assert(theron_v1_scene_cold_bus_read(&stage->runtime.host.bus,(uint16_t)(0x4f00u|offsets[j]),&opcode));
        assert(opcode==field);
    }
    assert(ram[0x1f1]==(uint8_t)(handler+3u) && ram[0x1f2]==(uint8_t)((handler+3u)>>8));

    assert(cd[24u*8192u+0x0fdb]==0 && cd[24u*8192u+0x0fdc]==0xa0 &&
        cd[24u*8192u+0x0fd7]==live_lo && cd[24u*8192u+0x0fd8]==live_hi);
    for (unsigned i=0x100b;i<=0x100d;i++) assert(ram[i]==0);
    for (unsigned i=0x107a;i<=0x10a2;i++) assert(ram[i]==0);
    for (unsigned i=0x10a3;i<=0x10f2;i++) assert(ram[i]==0xff);
    fprintf(stderr,"Native boot bridge reached the nested address step after %u steps and %u frames\n",steps,frames);
    /* Follow the actual source branch until the row counter reaches zero. */
    unsigned visited=0;
    for (unsigned extra=0; extra<20000000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x56d0 : 0x5656); extra++) {
        if (stage->runtime.host.cpu.pc==(jp ? 0x56ce : 0x5654)) {
            assert(stage->runtime.host.cpu.x<10);
            visited|=1u<<stage->runtime.host.cpu.x;
        }
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(visited==0x3ff && stage->runtime.host.cpu.pc==(jp ? 0x56d0 : 0x5656));
    assert(stage->runtime.host.cpu.sp==0xea && stage->runtime.host.cpu.x==0);
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x5599 : 0x551f); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5599 : 0x551f) && stage->runtime.host.cpu.sp==0xec);
    uint8_t prior,lo6,hi7;
    assert(theron_v1_scene_cold_bus_read(bus,0x4f9c,&prior));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x52c6 : 0x526d); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x52c6 : 0x526d) &&
        stage->runtime.host.cpu.sp==0xe8);
    assert(ram[0x1e9]==(uint8_t)(jp ? 0xac : 0x32) && ram[0x1ea]==(jp ? 0x55 : 0x55));
    assert(ram[0x1eb]==(uint8_t)(jp ? 0x9a : 0x20) && ram[0x1ec]==0x55);
    assert(theron_v1_scene_cold_bus_read(bus,0x4f9c,&lo6) && lo6==(uint8_t)(prior+1u));
    assert(theron_v1_scene_cold_bus_read(bus,0x4f9d,&lo6) &&
        theron_v1_scene_cold_bus_read(bus,0x4f9e,&hi7));
    assert(ram[6]==lo6 && ram[7]==hi7);
    uint8_t scale_lo,scale_hi;
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8b,&scale_lo));
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8c,&scale_hi));
    uint16_t service_scaled=(uint16_t)(((uint16_t)scale_hi<<8)/4u+scale_lo);
    uint16_t result=(uint16_t)(((uint16_t)(ram[6]|((uint16_t)ram[7]<<8))>>4)|0xf000u);
    for (unsigned extra=0; extra<10000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x55ad : 0x5533); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x55ad : 0x5533) &&
        stage->runtime.host.cpu.sp==0xea);
    assert(ram[6]==(uint8_t)result && ram[7]==(uint8_t)(result>>8));
    assert(ram[14]==(uint8_t)service_scaled && ram[15]==(uint8_t)(service_scaled>>8));
    uint8_t patch_lo,patch_hi,saved[]={ram[14],ram[15],ram[6],ram[7]};
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8d,&patch_lo) &&
        theron_v1_scene_cold_bus_read(bus,0x4f8e,&patch_hi));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=0x4f7a; extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==0x4f7a && stage->runtime.host.cpu.sp==0xe4);
    uint8_t v;
    assert(theron_v1_scene_cold_bus_read(bus,jp ? 0x5607 : 0x558d,&v) && v==patch_lo);
    assert(theron_v1_scene_cold_bus_read(bus,jp ? 0x5608 : 0x558e,&v) && v==patch_hi);
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8d,&v) && v==4);
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8e,&v) && v==4);
    assert(ram[0x1e5]==(uint8_t)(jp ? 0x55cf : 0x5555) && ram[0x1e6]==0x55);
    for (unsigned j=0;j<4;j++) assert(ram[0x1e7+j]==saved[3u-j]);
    uint8_t callback_x=stage->runtime.host.cpu.x, callback_y=stage->runtime.host.cpu.y;
    uint8_t delay_count;
    assert(theron_v1_scene_cold_bus_read(bus,0x4fd4,&delay_count));
    bool outer_seen[256]={0};
    for (unsigned extra=0; extra<3000000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x55d0 : 0x5556); extra++) {
        if (stage->runtime.host.cpu.pc==0x4f7fu)
            outer_seen[stage->runtime.host.cpu.x]=true;
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x55d0 : 0x5556) &&
        stage->runtime.host.cpu.sp==0xe6 && stage->runtime.host.cpu.x==callback_x &&
        stage->runtime.host.cpu.y==callback_y);
    for (unsigned x=0;x<256;x++)
        assert(outer_seen[x]==(delay_count ? x>0 && x<=delay_count : true));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x5630 : 0x55b6); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5630 : 0x55b6) &&
        stage->runtime.host.cpu.sp==0xe2);
    assert(ram[0x1e3]==(uint8_t)(jp ? 0x560a : 0x5590) &&
        ram[0x1e4]==(uint8_t)(jp ? 0x56 : 0x55) &&
        ram[0x1e5]==(uint8_t)(jp ? 0x55d1 : 0x5557) && ram[0x1e6]==0x55);
    uint8_t prior_5a=ram[0x5a], saved_args[]={ram[6],ram[7],ram[14],ram[15]};
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x551a : 0x54a0); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x551a : 0x54a0) &&
        stage->runtime.host.cpu.sp==0xda && ram[0x5a]==(uint8_t)(prior_5a-1u));
    /* Follow the actual callback and tail on private RAM. PCE Fast's
     * IOWrite steals one cycle on absolute VDC stores, while ST0 calls
     * VDC_Write_ST directly. Check both opcodes and their timing. */
    {
        TheronV1SceneColdMappedBus probe=*bus;
        TheronV1ColdCpu c=stage->runtime.host.cpu;
        uint8_t *copy=malloc(probe.storage.main_size);
        TheronV1ColdMemoryValidity validity;
        assert(copy);
        memcpy(copy,probe.storage.main_ram,probe.storage.main_size);
        probe.storage.main_ram=copy;
        if (probe.validity) { validity=*probe.validity; probe.validity=&validity; }
        probe.storage.read_other=probe_vdc_read;
        probe.storage.write_other=probe_vdc_write;
        probe.storage.other_context=NULL;
        const uint16_t pcs[]={jp ? 0x551a : 0x54a0, jp ? 0x551e : 0x54a4,
            jp ? 0x5523 : 0x54a9, jp ? 0x5526 : 0x54ac,
            jp ? 0x567c : 0x5602, jp ? 0x5681 : 0x5607};
        unsigned seen=0;
        for (unsigned j=0;j<40 && seen!=0x3fu;j++) {
            for (unsigned i=0;i<6;i++) if (c.pc==pcs[i]) {
                uint8_t opcode;
                assert(theron_v1_scene_cold_bus_read(&probe,c.pc,&opcode));
                assert(opcode==((i==0 || i==3) ? 0x03 : 0x8d));
                unsigned cycles=0;
                assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
                assert(c.pc==(uint16_t)(pcs[i]+(opcode==0x03 ? 2u : 3u)));
                assert(cycles==(opcode==0x03 ? 4u : 6u));
                seen|=1u<<i;
                goto next_tile_io;
            }
            {
                unsigned cycles=0;
                assert(theron_v1_native_loaded_entry_step(&probe,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            }
            next_tile_io:;
        }
        assert(seen==0x3fu);
        free(copy);
    }

    assert(ram[0x1db]==(uint8_t)(jp ? 0x5674 : 0x55fa) &&
        ram[0x1dc]==(jp ? 0x56 : 0x55));
    assert(ram[0x1dd]==(uint8_t)(jp ? 0x563d : 0x55c3) &&
        ram[0x1de]==(jp ? 0x56 : 0x55));
    for (unsigned j=0;j<4;j++) assert(ram[0x1df+j]==saved_args[3u-j]);
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x563e : 0x55c4); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x563e : 0x55c4));
    uint8_t tail_count,tail_wordlo=ram[6],tail_wordhi=ram[7],bytelo=ram[14],bytehi=ram[15];
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8d,&tail_count));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x5647 : 0x55cd); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5647 : 0x55cd) &&
        stage->runtime.host.cpu.sp==0xde && stage->runtime.host.cpu.x==(uint8_t)(tail_count-2u));
    assert(ram[6]==(uint8_t)(tail_wordlo+1u) && ram[7]==(uint8_t)(tail_wordhi+(tail_wordlo==0xff)));
    assert(ram[14]==(uint8_t)(bytelo+1u) && ram[15]==(uint8_t)(bytehi+(bytelo==0xff)));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x5670 : 0x55f6); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5670 : 0x55f6) &&
        stage->runtime.host.cpu.sp==0xda);
    assert(ram[0x1db]==(uint8_t)(jp ? 0x565b : 0x55e1) &&
        ram[0x1dc]==(jp ? 0x56 : 0x55) &&
        ram[0x1dd]==(uint8_t)(jp ? 0x5648 : 0x55ce));
    uint16_t vram_addr=(uint16_t)(ram[14]|((uint16_t)ram[15]<<8));
    uint8_t vram_lo=ram[6],vram_hi=ram[7];
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x565c : 0x55e2); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x565c : 0x55e2) &&
        stage->runtime.host.cpu.sp==0xdc && ram[0x5a]==0 && vdc->ports.selected==2);
    unsigned va=(2u*(unsigned)vram_addr)%THERON_V1_VDC_VRAM_BYTES;
    assert(vdc->vram[va]==vram_lo && vdc->vram[(va+1u)%THERON_V1_VDC_VRAM_BYTES]==vram_hi);
    uint8_t repeat_x=stage->runtime.host.cpu.x;
    uint16_t repeat_value=(uint16_t)(ram[14]|((uint16_t)ram[15]<<8));
    unsigned repeat_count=repeat_x ? repeat_x : 256u;
    for (unsigned extra=0; extra<100000 && stage->runtime.host.cpu.pc!=(jp ? 0x5649 : 0x55cf); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5649 : 0x55cf) &&
        stage->runtime.host.cpu.sp==0xde && stage->runtime.host.cpu.x==0);
    assert((uint16_t)(ram[14]|((uint16_t)ram[15]<<8))==(uint16_t)(repeat_value+repeat_count));
    uint8_t saved_tail[]={ram[0x1e2],ram[0x1e1],ram[0x1e0],ram[0x1df]};
    uint16_t tail_pc=jp ? 0x560b : 0x5591;
    for (unsigned extra=0; extra<1000 && stage->runtime.host.cpu.pc!=tail_pc; extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==tail_pc && stage->runtime.host.cpu.sp==0xe4);
    static const unsigned tail_zp[]={6,7,14,15};
    for (unsigned j=0;j<4;j++) assert(ram[tail_zp[j]]==saved_tail[j]);
    uint16_t old_row=(uint16_t)(ram[14]|((uint16_t)ram[15]<<8));
    uint16_t old_addr=(uint16_t)(ram[6]|((uint16_t)ram[7]<<8));
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8e,&count));
    for (unsigned extra=0; extra<1000 &&
         stage->runtime.host.cpu.pc!=(jp ? 0x5630 : 0x55b6); extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x5630 : 0x55b6) &&
        stage->runtime.host.cpu.sp==0xe1);
    assert(stage->runtime.host.cpu.x==(uint8_t)(count-2u));
    assert((uint16_t)(ram[14]|((uint16_t)ram[15]<<8))==(uint16_t)(old_row+0x40u));
    assert((uint16_t)(ram[6]|((uint16_t)ram[7]<<8))==(uint16_t)(old_addr+3u));
    assert(ram[0x1e2]==(uint8_t)(jp ? 0x5617 : 0x559d) &&
        ram[0x1e3]==(jp ? 0x56 : 0x55) &&
        ram[0x1e4]==(uint8_t)(count-2u));

    uint8_t second_saved[4]={0}; bool second_seen=false;
    uint16_t second_return=jp ? 0x5623 : 0x55a9;
    for (unsigned extra=0; extra<3000000 && stage->runtime.host.cpu.pc!=second_return; extra++) {
        if (stage->runtime.host.cpu.pc==(jp ? 0x5621 : 0x55a7)) {
            second_saved[0]=ram[6]; second_saved[1]=ram[7];
            second_saved[2]=ram[14]; second_saved[3]=ram[15]; second_seen=true;
        }
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(second_seen && stage->runtime.host.cpu.pc==second_return && stage->runtime.host.cpu.sp==0xe4);
    static const unsigned second_zp[]={6,7,14,15};
    for (unsigned j=0;j<4;j++) assert(ram[second_zp[j]]==second_saved[j]);
    for (unsigned extra=0; extra<1000 && stage->runtime.host.cpu.pc==second_return; extra++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(stage->runtime.host.cpu.pc==(jp ? 0x55d2 : 0x5558) &&
        stage->runtime.host.cpu.sp==0xe6);
    unsigned loops=0;
    for (; loops<30000000 && !(stage->runtime.host.cpu.pc==(jp ? 0x5609 : 0x558f) &&
        ram[0x1e9]==(uint8_t)(jp ? 0x5605 : 0x558b)); loops++) {
        r=theron_v1_native_boot_bridge_step(bridge,32);
        if (r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_native_boot_bridge_next_frame(bridge));
        else assert(r==THERON_BOOT_BRIDGE_STEP);
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while (audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    uint8_t final_lo,final_hi;
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8d,&final_lo));
    assert(theron_v1_scene_cold_bus_read(bus,0x4f8e,&final_hi));
    uint8_t target_lo,target_hi;
    assert(theron_v1_scene_cold_bus_read(bus,jp ? 0x5607 : 0x558d,&target_lo));
    assert(theron_v1_scene_cold_bus_read(bus,jp ? 0x5608 : 0x558e,&target_hi));
    assert(loops>100 && loops<30000000 && final_lo==target_lo && final_hi==target_hi);
    assert(stage->runtime.host.cpu.sp==0xe8);
    assert(ram[0x1e9]==(uint8_t)(jp ? 0x5605 : 0x558b));
    /* Exercise the authentic bank-$80 command with the captured caller
     * frame. Restore the live test fixture after this independent check. */
    {
        uint8_t *saved_ram=malloc(8192), *saved_cd=malloc(262144);
        assert(saved_ram && saved_cd);
        memcpy(saved_ram,ram,8192); memcpy(saved_cd,cd,262144);
        TheronV1ColdCpu c=stage->runtime.host.cpu;
        c.pc=0x49d3; c.sp=0xf9; c.y=0;
        static const uint8_t frame[]={0xbc,0x42,0x9c,0x42,0x60,0x4d};
        for (unsigned i=0;i<sizeof frame;i++)
            assert(theron_v1_scene_cold_bus_write(bus,(uint16_t)(0x21fau+i),frame[i]));
        uint8_t lo,hi,value;
        assert(theron_v1_scene_cold_bus_read(bus,0x201c,&lo));
        assert(theron_v1_scene_cold_bus_read(bus,0x201d,&hi));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)((lo|((uint16_t)hi<<8))+1u),&value));
        for (unsigned i=0;i<100 && c.pc!=0x4f5e;i++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(bus,&c,&cycles)==THERON_LOADED_ENTRY_STEP);
            assert(cycles);
        }
        assert(c.pc==0x4f5e && c.sp==0xf5);
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(bus,0x4ec2,&v) && v==value);
        assert(theron_v1_scene_cold_bus_read(bus,0x4ec1,&v));
        uint8_t index=v, tablelo, tablehi;
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x4d7cu+(uint8_t)(2u*index)),&tablelo));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(0x4d7du+(uint8_t)(2u*index)),&tablehi));
        uint16_t entry=(uint16_t)(tablelo|((uint16_t)tablehi<<8));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(entry+1u),&tablelo));
        assert(theron_v1_scene_cold_bus_read(bus,(uint16_t)(entry+2u),&tablehi));
        assert(theron_v1_scene_cold_bus_read(bus,0x4ec3,&v) && v==tablelo);
        assert(theron_v1_scene_cold_bus_read(bus,0x4ec4,&v) && v==tablehi);
        memcpy(ram,saved_ram,8192); memcpy(cd,saved_cd,262144);
        free(saved_ram); free(saved_cd);
        puts("PASS: authentic stage command and nested transfer setup");
    }
cleanup_case:
    theron_v1_native_boot_bridge_close(bridge);
    assert(!drive.cdda && !power->adpcm_bus.cdda);
    theron_v1_cd_media_close(m19); theron_v1_cd_media_close(m2);
    free(power); free(vdc); free(ram); free(cd); free(profile); free(font_card);
    }
    free(t2); free(t19);
    return 0;
}
