#include "theron_v1_native_reset_irq.h"
#include "theron_v1_native_cd_coordinator.h"
#include "theron_v1_native_game_ram_irq.h"
#include "theron_v1_native_irq_graphics.h"
#include "theron_v1_native_irq_vdc.h"
#include "theron_v1_scene_physical_pad.h"
#include "theron_v1_scene_physical_video_io.h"
#include "theron_v1_track02.h"
#include "theron_v1_cd_drive.h"
#include "theron_v1_native_save_boot.h"
#include "theron_v1_syscard_bm_read_empty.h"
#include "theron_v1_native_bm_coordinator.h"
#include "theron_v1_native_bram_file.h"
#include "theron_v1_native_loaded_entry.h"
#include "theron_v1_syscard_cd_context.h"
#include "theron_v1_syscard_cd_init.h"
#include "theron_v1_syscard_cd_exec.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t ram[8192],cd[THERON_COLD_BUS_CD_BYTES],backup[2048];
static uint8_t rom[THERON_COLD_BUS_ROM_BYTES];
static bool have_rom;
typedef struct { unsigned count[6],vdc[4]; } PostIo;
static unsigned status_reads;
static bool delete_read(void *ctx,uint32_t a,uint8_t *v)
{
    (void)ctx;
    if(a==0x1fe000u) { *v=status_reads++==1u ? 0u : 0x20u; return true; }
    if(a==0x1ff803u) { *v=0; return true; }
    return false;
}
static bool delete_write(void *ctx,uint32_t a,uint8_t v)
{ (void)ctx; (void)a; (void)v; return true; }
static bool delete_speed(void *ctx,bool high) { (void)ctx; (void)high; return true; }
static bool delete_scan(void *ctx,TheronV1HostScanEvent e,unsigned line,int event)
{ (void)ctx; (void)e; (void)line; (void)event; return true; }
static void delete_service(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    const char *path=getenv("FIRESTAFF_THERON_BRAM_RESTART_US");
    assert(path);
    bool exists=false;
    assert(theron_v1_native_bram_load(path,backup,&exists) && exists);
    assert(theron_v1_native_bram_game_valid(backup));
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
    theron_v1_vdc_device_init(vdc);
    TheronV1VdcDisplayClock video={0}; TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1HostAudioClockBridge clock={0};
    uint8_t control=0;
    assert(theron_v1_vdc_display_frame_begin(&video,vdc));
    assert(theron_v1_host_line_clock_bind(&line,&video,&control,0,0,delete_scan,NULL));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    b->storage.read_other=delete_read; b->storage.write_other=delete_write;
    TheronV1SceneColdHost host={.bus=*b,.cpu=*c,.bound=true};
    TheronV1ColdStage2Timed stage={.host=&host,.audio=&clock,.bound=true,.service_wait=true};
    TheronV1NativeBmCoordinator coord={0};
    assert(theron_v1_native_bm_begin(&coord,&stage,true,THERON_CPU_CLOCK_HIGH));
    TheronV1NativeBmResult result=THERON_NATIVE_BM_STEP;
    TheronV1CpuIrqSample idle={0};
    unsigned steps=0;
    while ((result==THERON_NATIVE_BM_STEP || result==THERON_NATIVE_BM_FRAME) && steps++<200000) {
        if(result==THERON_NATIVE_BM_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        result=theron_v1_native_bm_step(&coord,idle,delete_speed,NULL,20);
        int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,mix,THERON_V1_ADPCM_MIX_MAX));
    }
    if(result!=THERON_NATIVE_BM_WAIT)
        fprintf(stderr,"delete result=%d pc=%04x sp=%02x steps=%u\\n",result,host.cpu.pc,host.cpu.sp,steps);
    assert(result==THERON_NATIVE_BM_WAIT);
    status_reads=0;
    TheronV1BmReadResult q;
    do { q=theron_v1_syscard_bm_read_empty_poll(&stage.bm_read,&host.cpu); }
    while(q==THERON_BM_READ_HIGH || q==THERON_BM_READ_LOW);
    assert(q==THERON_BM_READ_RETURNED && host.cpu.a==0 && !host.bus.backup_enabled);
    assert(backup[6]==0x10 && backup[7]==0x80 && !backup[16] && !backup[17]);
    *b=host.bus; *c=host.cpu;
    free(vdc);
}
static bool prefix_read(void *ctx,uint32_t addr,uint8_t *value)
{ (void)ctx; (void)addr; (void)value; return false; }
static bool prefix_write(void *ctx,uint32_t addr,uint8_t value)
{ (void)ctx; (void)addr; (void)value; return false; }
static bool post_io(void *context,uint32_t physical,uint8_t value)
{
    PostIo *io=context;
    if((physical>>13)!=0xffu) return false;
    unsigned a=physical&8191u;
    if(a<4u) { ++io->vdc[a]; return true; }
    if(a>=0x402u && a<=0x405u && value==0) { ++io->count[a-0x400u]; return true; }
    return false;
}

static void run(const char *path,unsigned slot,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    unsigned sector=slot==6 ? 0 : 4+4*slot;
    assert(!fseek(f,(long)((jp?224u:225u)+0x3c3u+sector)*2352L+16L,SEEK_SET));
    assert(fread(cd+24u*8192u,1,2048,f)==2048); fclose(f);
    memset(ram,0x55,sizeof ram);
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .system_rom=have_rom ? rom : NULL,.rom_size=have_rom ? sizeof rom : 0};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x6d,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu c={.pc=0x4000,.sp=0xe7,.a=0x71,.x=0x23,.y=0x45,.p=0x83};
    unsigned total=0,n=0;
    for(unsigned i=0;i<8;i++) {
        unsigned cycles=999;
        uint16_t pc=c.pc;
        TheronV1SaveBootResult r=theron_v1_native_save_boot_step(&bus,&c,&cycles);
        if(r==THERON_SAVE_BOOT_INVALID)
            fprintf(stderr,"save boot slot=%u pc=%04x p=%02x step=%u\n",slot,pc,c.p,i);
        assert(r!=THERON_SAVE_BOOT_INVALID);
        if(r==THERON_SAVE_BOOT_TII) {
            assert(slot==6 && c.pc==0x4002 && cycles==0 && ram[0]==0);
            /* The transfer is owned by the shared timed block-transfer
             * scheduler. Model its completed state for this prefix test. */
            for(unsigned j=0;j<15;j++) ram[j+1]=ram[j];
            c.pc=0x4009; total+=17+6*15; continue;
        }
        total+=cycles;
        if(r==THERON_SAVE_BOOT_FADE) {
            assert(c.pc==0xe02d && c.sp==0xe5 && ram[0x1e6]==(slot==6?0x11:0x0d) &&
                   ram[0x1e7]==0x40 && ram[0x700]==(slot==6?8:9));
            if(slot!=6) assert(ram[0x701]==slot);
            assert(total==(slot==6 ? 4+107+2+5+2+7 : 2+5+2+5+2+7));
            assert(c.a==0 && c.x==0x23 && c.y==0x45);
            /* Complete the fade's RTS at the authentic caller. */
            c.pc=slot==6 ? 0x4012 : 0x400e; c.sp=0xe7;
            for(unsigned j=0;j<3;j++) {
                unsigned ncycles=0;
                TheronV1SaveBootResult q=theron_v1_native_save_boot_step(&bus,&c,&ncycles);
                assert(ncycles==(j==0 ? 2u : j==1 ? 4u : 7u));
                if(j<2) assert(q==THERON_SAVE_BOOT_STEP);
                else assert(q==THERON_SAVE_BOOT_PSG);
            }
            assert(c.pc==0xe0d8 && c.sp==0xe5 && ram[0xff]==1 &&
                ram[0x1e6]==(slot==6 ? 0x18 : 0x14) && ram[0x1e7]==0x40);
            assert(theron_v1_native_save_boot_psg_caller(&bus,slot==6 ? 0x4018 : 0x4014));
            assert(!theron_v1_native_save_boot_psg_caller(&bus,slot==6 ? 0x4014 : 0x4018));
            n++; break;
        }
    }
    assert(n==1);
    PostIo io={0};
    bus.storage.write_other=post_io; bus.storage.other_context=&io;
    c=(TheronV1ColdCpu){.pc=slot==6 ? 0x4019 : 0x4015,.sp=0xff,.p=0x84};
    uint16_t post=c.pc;
    unsigned post_steps=0;
    while(c.pc!=(uint16_t)(post+0x2bu) && post_steps++<4000u) {
        unsigned cycles=0;
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles) && cycles);
    }
    assert(post_steps<4000u && c.sp==0xff && c.x==0 && c.y==0 && (c.p&2u));
    assert(io.vdc[0]==1 && io.vdc[2]==1 && io.vdc[3]==1);
    assert(io.count[2]==1 && io.count[3]==1 && io.count[4]==512 && io.count[5]==512);
    assert((ram[0xf3]&0xc0u)==0 && ram[0xf5]==0);
    unsigned cycles=0;
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles) && cycles==7 &&
           c.pc==0xe05a && c.sp==0xfd && ram[0x1fe]==(uint8_t)(post+45u) && ram[0x1ff]==0x40);
    static const uint16_t pcs[]={0xf02d,0xf030,0xf033,0,0,0};
    for(unsigned i=0;i<6;i++) {
        if(i==0) {
            uint8_t old=ram[0x1fe]; ram[0x1fe]^=1;
            TheronV1ColdCpu before=c; unsigned untouched=123;
            assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
            assert(!memcmp(&c,&before,sizeof c) && untouched==123); ram[0x1fe]=old;
        }
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&cycles));
        if(i<3) assert(c.pc==pcs[i]);
        assert(cycles==(i==0 ? 4u : i==1 || i==2 ? 5u : i==3 ? 7u : 2u));
    }
    assert(c.pc==post+50u && c.sp==0xff && c.x==3 && c.y==0 && (c.p&3u)==3u);
    uint16_t target=slot==6 ? 0x4141 : 0x413d;
    unsigned ncycles=0;
    uint16_t wrapper=slot==6 ? 0x40e1 : 0x40dd;
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==wrapper && c.sp==0xfd);
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==target && c.sp==0xfb &&
           ram[0x1fc]==(uint8_t)(wrapper+2u) && ram[0x1fd]==0x40);
    for(unsigned i=0;i<35u;i++) {
        uint8_t *p=cd+24u*8192u+(target-0x4000u)+i,old=*p;
        *p^=1u; TheronV1ColdCpu before=c; unsigned untouched=123;
        assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
        assert(!memcmp(&c,&before,sizeof c) && untouched==123); *p=old;
    }
    for(unsigned i=0;i<16u;i++) {
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles));
        assert(ncycles==(i&1u ? 4u : 2u));
    }
    assert(c.pc==target+32u && ram[0xfd]==1 && ram[0xfe]==0 && ram[0xff]==0);
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           ncycles==7 && c.pc==0xe04e && c.sp==0xf9 &&
           ram[0x1fa]==(uint8_t)(target+34u) && ram[0x1fb]==0x41);
    assert(theron_v1_native_save_boot_bm_caller(&bus,&c));
    for(unsigned i=0;i<6u;i++) {
        uint8_t old=ram[0x1fa+i]; ram[0x1fa+i]^=1u;
        assert(!theron_v1_native_save_boot_bm_caller(&bus,&c)); ram[0x1fa+i]=old;
    }
    /* A missing record takes the source's BM_DELETE cleanup path.
     * Check the live JSR frame, then resume after the BIOS return. */
    TheronV1ColdCpu read_call=c;
    uint8_t read_ram[8192]; memcpy(read_ram,ram,sizeof ram);
    c.pc=target+35u; c.sp=0xfb; c.a=1;
    for(unsigned i=0;i<7u;i++)
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles));
    assert(c.pc==0xe054u && c.sp==0xf9u && ncycles==7u &&
           ram[0xf8]==(slot==6 ? 0xaa : 0xa6) && ram[0xf9]==0x41 &&
           ram[0x1fa]==(uint8_t)(target+49u) && ram[0x1fb]==0x41);
    assert(theron_v1_native_save_boot_bm_caller(&bus,&c));
    bus.storage.read_other=prefix_read; bus.storage.write_other=prefix_write;
    TheronV1BmPrefix prefix={0};
    assert(theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&c,true,THERON_CPU_CLOCK_HIGH));
    prefix=(TheronV1BmPrefix){0};
    assert(!theron_v1_syscard_bm_prefix_begin(&prefix,&bus,&c,false,THERON_CPU_CLOCK_HIGH));
    bus.storage.read_other=NULL; bus.storage.write_other=NULL;
    ram[0x1fa]^=1u;
    assert(!theron_v1_native_save_boot_bm_caller(&bus,&c));
    ram[0x1fa]^=1u;
    ram[0xf8]^=1u;
    assert(!theron_v1_native_save_boot_bm_caller(&bus,&c));
    ram[0xf8]^=1u;
    TheronV1SceneColdMappedBus before_delete=bus;
    uint8_t before_delete_ram[8192]; memcpy(before_delete_ram,ram,sizeof ram);
    if(getenv("FIRESTAFF_THERON_BRAM_RESTART_US")) {
        delete_service(&bus,&c);
        assert(c.pc==target+50u && c.sp==0xfb);
    }
    bus=before_delete; memcpy(ram,before_delete_ram,sizeof ram);
    c.pc=target+50u; c.sp=0xfb;
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) && (c.p&1u));
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           c.pc==wrapper+3u && c.sp==0xfd);
    assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) &&
           c.pc==wrapper+6u);
    bus.storage.read_other=delete_read; bus.storage.write_other=delete_write;
    ram[0x242]=0x53;
    unsigned mode_steps=0;
    while(c.pc!=wrapper+11u && mode_steps++<30u) {
        uint16_t pc=c.pc;
        bool ok=theron_v1_native_save_boot_post_step(&bus,&c,&ncycles);
        if(!ok) fprintf(stderr,"mode failed pc=%04x sp=%02x slot=%u\\n",pc,c.sp,slot);
        assert(ok && ncycles);
    }
    assert(c.pc==wrapper+11u && c.sp==0xfdu && ram[0x242]==0x13u &&
           ram[0xf7]==9u);
    memcpy(ram,read_ram,sizeof ram); c=read_call;
    /* Simulate the BIOS returning to the real inner JSR frame. */
    c.pc=target+35u; c.sp=0xfb; c.a=0;
    for(unsigned i=0;i<6u;i++)
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles));
    assert(c.pc==(uint16_t)(post+53u) && c.sp==0xff && !(c.p&1u));
    unsigned untouched=123; TheronV1ColdCpu stopped=c;
    for(unsigned mode=0;mode<(have_rom ? 2u : 1u);mode++) {
        const uint8_t *saved_rom=bus.storage.system_rom;
        size_t saved_size=bus.storage.rom_size;
        TheronV1ColdCpu saved_cpu=c;
        uint8_t saved_mpr3=bus.mpr[3];
        if(mode || !have_rom) { bus.storage.system_rom=NULL; bus.storage.rom_size=0; }
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) && ncycles==5);
        assert(theron_v1_native_save_boot_post_step(&bus,&c,&ncycles) && ncycles==5);
        assert(c.pc==post+58u && bus.mpr[3]==0x80u);
        unsigned length=0;
        assert(theron_v1_native_save_boot_tii(&bus,&c,&length));
        assert(length==(slot==6 ? 0xe1u : 0xddu));
        for(unsigned i=0;i<11u;i++) {
            uint8_t *p=cd+24u*8192u+(post+53u-0x4000u)+i,old=*p;
            *p^=1u; unsigned unchanged=123;
            assert(!theron_v1_native_save_boot_tii(&bus,&c,&unchanged) && unchanged==123);
            *p=old;
        }
        bus.mpr[3]^=1u;
        assert(!theron_v1_native_save_boot_tii(&bus,&c,&length));
        bus.mpr[3]^=1u;
        /* Separate the copied destination from the source for mutation checks. */
        memcpy(cd+25u*8192u,cd+24u*8192u,8192u);
        bus.mpr[2]=0x81;
        for(unsigned i=0;i<length;i++) {
            uint8_t v;
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x4000u+i),&v));
            assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x6000u+i),v));
        }
        c.pc=post+65u;
        bool done=false;
        for(unsigned i=0;i<0x6bu;i++) {
            uint8_t *p=cd+24u*8192u+i,old=*p;
            *p^=1u; TheronV1ColdCpu before=c; unsigned untouched=123;
            assert(!theron_v1_native_save_boot_map(&bus,&c,&untouched,&done));
            assert(!memcmp(&c,&before,sizeof c) && untouched==123); *p=old;
        }
        for(unsigned i=0;i<9u;i++) {
            assert(theron_v1_native_save_boot_map(&bus,&c,&ncycles,&done));
            assert(ncycles==((i&1u)?2u:5u) && done==(i==8u));
        }
        assert(c.pc==post+79u && c.sp==0xff && bus.mpr[2]==0x80u &&
            bus.mpr[3]==0x81u && bus.mpr[4]==0x82u &&
            bus.mpr[5]==0x83u && bus.mpr[6]==0x84u && c.a==0x84u);
        uint8_t expected[4];
        uint16_t table=slot==6 ? 0x40da : 0x40d6;
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(table+i),&expected[i]));
        bool service=false;
        for(unsigned i=0;i<20u;i++) {
            assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service));
            assert(service==(i==19u));
        }
        assert(c.pc==0xe009 && c.sp==0xfb &&
            ram[0x1fc]==(uint8_t)(post+180u) && ram[0x1fd]==0x40 &&
            ram[0x1fe]==(uint8_t)(post+80u) && ram[0x1ff]==0x40);
        assert(ram[0xf8]==expected[3] && ram[0xfc]==expected[0] &&
            ram[0xfe]==expected[1] && ram[0xfd]==expected[2] &&
            ram[0xfa]==0 && ram[0xfb]==0x30 && ram[0xff]==1);
        assert(theron_v1_syscard_cd_save_boot_context(&bus,c.sp,0));
        for(unsigned i=0;i<4u;i++) {
            uint8_t old=ram[0x1fc+i]; ram[0x1fc+i]^=1u;
            assert(!theron_v1_syscard_cd_save_boot_context(&bus,c.sp,0));
            ram[0x1fc+i]=old;
        }
        unsigned initcycles=0;
        assert(theron_v1_syscard_cd_init_step(&bus,&c,&initcycles)==THERON_CD_INIT_STEP &&
               c.pc==0xec05 && initcycles==4);
        /* Simulate the CD service returning with the BSR frame retained. */
        c.pc=(uint16_t)(post+181u); c.sp=0xfd; c.a=0;
        assert(theron_v1_syscard_cd_save_boot_return(&bus,c.sp,c.pc));
        for(unsigned i=0;i<4u;i++) {
            unsigned next=0;
            assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next));
            assert(next==(i==3u ? 2u : 0u));
        }
        assert(c.pc==post+101u && c.sp==0xff);
        c.pc=(uint16_t)(post+181u); c.sp=0xfd; c.a=1;
        unsigned next=0;
        assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next));
        assert(theron_v1_native_save_boot_cd_return(&bus,&c,&ncycles,&next) &&
            next==1u && c.pc==post+142u && c.sp==0xfd);
        /* Successful retry exits the BSR, then the first descriptor calls
         * CD_EXEC directly. The destination can overwrite the caller. */
        c.pc=(uint16_t)(post+101u); c.sp=0xff;
        uint8_t first_expected[4];
        uint16_t first_table=slot==6 ? 0x40d3u : 0x40cfu;
        for(unsigned i=0;i<4;i++)
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(first_table+i),&first_expected[i]));
        for(unsigned i=0;i<18u;i++) {
            assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service));
            assert(!service);
        }
        assert(theron_v1_native_save_boot_cd(&bus,&c,&ncycles,&service) && service);
        assert(c.pc==0xe00f && c.sp==0xfd && ram[0x1fe]==(uint8_t)(post+139u) &&
            ram[0x1ff]==0x40 && ram[0xfa]==0 && ram[0xfb]==0x40 && ram[0xff]==1 &&
            ram[0xfc]==first_expected[0] && ram[0xfe]==first_expected[1] &&
            ram[0xfd]==first_expected[2] && ram[0xf8]==first_expected[3]);
        assert(theron_v1_syscard_cd_save_exec_frame(&bus,c.sp,0));
        for(unsigned i=0;i<2;i++) {
            ram[0x1fe + i]^=1u;
            assert(!theron_v1_syscard_cd_save_exec_frame(&bus,c.sp,0));
            ram[0x1fe + i]^=1u;
        }
        for(unsigned i=0;i<7u;i++) {
            TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&bus,&c,&ncycles);
            assert(r==(i==6u ? THERON_CD_EXEC_READ : THERON_CD_EXEC_STEP));
        }
        assert(c.pc==0xec05 && c.sp==0xfb && ram[0x1fc]==0xf7 && ram[0x1fd]==0xeb);
        /* Simulate the read completing after replacing the caller code. */
        uint8_t *caller=cd+24u*8192u+(post+137u-0x4000u),old=*caller;
        *caller^=1u; c.pc=0xebf8; c.sp=0xfd; c.a=0;
        for(unsigned i=0;i<5u;i++) {
            TheronV1CdExecResult r=theron_v1_syscard_cd_exec_step(&bus,&c,&ncycles);
            assert(r==(i==4u ? THERON_CD_EXEC_JUMP : THERON_CD_EXEC_STEP));
        }
        assert(c.pc==0x4000 && c.sp==0xff); *caller=old;
        bus.mpr[2]=0x80; bus.mpr[4]=0x82; bus.mpr[5]=0x83; bus.mpr[6]=0x6d;
        bus.storage.system_rom=saved_rom; bus.storage.rom_size=saved_size;
        bus.mpr[3]=saved_mpr3; c=saved_cpu;
    }
    for(unsigned i=0;i<0x35u;i++) {
        uint8_t *p=cd+24u*8192u+(post-0x4000u)+i,old=*p;
        *p^=1u; c=(TheronV1ColdCpu){.pc=post,.sp=0xff}; stopped=c;
        assert(!theron_v1_native_save_boot_post_step(&bus,&c,&untouched));
        assert(!memcmp(&c,&stopped,sizeof c) && untouched==123); *p=old;
    }
    unsigned base=slot==6 ? 0x12u : 0x0eu;
    uint16_t raw=(uint16_t)(0x4000u+base+6u);
    for(unsigned i=0;i<7;i++) {
        uint8_t *p=cd+24u*8192u+base+i,old=*p;
        *p^=0x80;
        assert(!theron_v1_native_save_boot_psg_caller(&bus,raw));
        TheronV1ColdCpu before={.pc=(uint16_t)(0x4000u+base),.sp=0xe7},bad=before;
        unsigned cycles=123;
        assert(theron_v1_native_save_boot_step(&bus,&bad,&cycles)==THERON_SAVE_BOOT_INVALID);
        assert(!memcmp(&bad,&before,sizeof bad) && cycles==123);
        *p=old;
    }
    /* Every byte of the actual entry must be checked before modifying CPU. */
    unsigned len=slot==6?17:14;
    for(unsigned i=0;i<len;i++) {
        uint8_t *p=cd+24u*8192u+i,old=*p;
        *p^=0x80;
        TheronV1ColdCpu before={.pc=0x4000,.sp=0xe7},bad=before;
        unsigned cycles=123;
        assert(theron_v1_native_save_boot_step(&bus,&bad,&cycles)==THERON_SAVE_BOOT_INVALID);
        assert(!memcmp(&bad,&before,sizeof bad) && cycles==123);
        *p=old;
    }
    bus.mpr[6]=0x6c;
    c=(TheronV1ColdCpu){.pc=0x4000,.sp=0xff};
    assert(theron_v1_native_save_boot_step(&bus,&c,&n)==THERON_SAVE_BOOT_INVALID);
}
/* The mapped $8000 startup calls write hardware registers. Record these
 * writes without advancing device time in this instruction-owner test. */
static bool directory_scan(void *context,TheronV1HostScanEvent event,unsigned line,int frame)
{ (void)context; (void)event; (void)line; (void)frame; return true; }
static TheronV1ColdCpu *directory_cpu;
static TheronV1CdDrive *directory_drive;
static TheronV1ScenePhysicalVideoIo directory_video;
static Theron_V1_VdcDevice directory_vdc;
static TheronV1VdcDisplayClock directory_display;
static TheronV1VcePalettePorts directory_vce;
static uint8_t directory_control, directory_table[0x24];
static unsigned directory_vdc_writes;
static TheronV1ScenePhysicalPad directory_pad;
static bool directory_video_active, directory_table_active;
static bool entry_io_read(void *ctx,uint32_t physical,uint8_t *value)
{
    (void)ctx;
    if (directory_video_active && (physical>>13)==0xffu && (physical&8191u)<0x800u)
        return theron_v1_scene_physical_video_io_read(&directory_video,physical,value);
    if (directory_video_active && physical==0x1ff000u)
        return theron_v1_scene_physical_pad_read(&directory_pad,physical,value);
    if (directory_drive) return theron_v1_cd_drive_read(directory_drive,physical,value);
    if ((physical>>13)!=0xffu) return false;
    switch (physical&8191u) {
    case 0x1800:
        /* Two successive controller observations: command phase, then
         * request for the command byte. These are bus inputs, not CPU state. */
        *value=directory_cpu && directory_cpu->pc==0xe90du ? 0x80u : 0x40u;
        return true;
    case 0x1802: *value=0x6fu; return true;
    default: return false;
    }
}

static bool entry_io_write(void *ctx,uint32_t physical,uint8_t value)
{
    unsigned *count=ctx;
    if (directory_video_active && (physical>>13)==0xffu && (physical&8191u)<0x800u) {
        unsigned offset=physical&8191u;
        if(directory_table_active && offset<0x400u) {
            unsigned k=directory_vdc_writes++;
            assert(k<sizeof directory_table && (offset&3u)==(k%3u==0 ? 0u : k%3u==1 ? 2u : 3u));
            assert(value==directory_table[k]);
        }
        return theron_v1_scene_physical_video_io_write(&directory_video,physical,value);
    }
    if (directory_video_active && physical==0x1ff000u)
        return theron_v1_scene_physical_pad_write(&directory_pad,physical,value);
    if (directory_drive) return theron_v1_cd_drive_write(directory_drive,physical,value);
    (void)value;
    if((physical>>13)!=0xffu) return false;
    ++*count;
    return true;
}

/* Advance the same live clock after the focused VBlank fixture starts.
 * Drain host audio so the bounded queue cannot obscure source execution. */
static void entry_clock_advance(TheronV1HostAudioClockBridge *clock,unsigned cycles)
{
    uint64_t remaining=(uint64_t)cycles*3u;
    while(remaining) {
        uint64_t used=0;
        TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(
            clock,remaining,8,&used);
        assert(used<=remaining); remaining-=used;
        if(z==THERON_V1_CLOCK_BRIDGE_FRAME)
            assert(theron_v1_host_audio_clock_next_frame(clock));
        else assert(z==THERON_V1_CLOCK_BRIDGE_ADVANCED && !remaining);
    }
    int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
    while(clock->audio->pending)
        assert(theron_v1_adpcm_schedule_mix(clock->audio,stereo,THERON_V1_ADPCM_MIX_MAX));
}

/* Read the actual first CD_EXEC payload. The 17 sectors fill banks
 * $80..$84, so the $8000 call comes from the same authentic transfer. */
static void first_exec_entry(const char *path,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f);
    for(unsigned i=0;i<0x11u;i++) {
        assert(!fseek(f,(long)((jp?224u:225u)+0x3e7u+i)*2352L+16L,SEEK_SET));
        assert(fread(cd+24u*8192u+i*2048u,1,2048,f)==2048);
    }
    /* Earlier stage-three CD data remains in work RAM after CD_EXEC.
     * This sector supplies the vector trampoline and subsequent pointer
     * target. Preserve its original bytes rather than constructing code. */
    uint8_t resident[2048];
    assert(!fseek(f,(long)((jp?224u:225u)+0x3e4u)*2352L+16L,SEEK_SET));
    assert(fread(resident,1,sizeof resident,f)==sizeof resident);
    fclose(f);
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1800u,resident,sizeof resident);
    unsigned io_writes=0;
    TheronV1SceneColdBusStorage storage={.main_ram=ram,.main_size=sizeof ram,
        .cd_ram=cd,.cd_size=sizeof cd,.backup_ram=backup,.backup_size=sizeof backup,
        .system_rom=have_rom ? rom : NULL,.rom_size=have_rom ? sizeof rom : 0,
        .read_other=entry_io_read,.write_other=entry_io_write,.other_context=&io_writes};
    uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x84,0};
    TheronV1SceneColdMappedBus bus;
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu c={.pc=0x4000,.sp=0xff,.a=0,.x=0xff,.y=0x45,.p=3};
    /* Every byte of the entry signature must be authentic. */
    for(unsigned i=0;i<19u;i++) {
        uint8_t *v=cd+24u*8192u+i,old=*v; *v^=1u;
        TheronV1ColdCpu before=c; unsigned n=123;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_INVALID) fprintf(stderr,"mutate i=%u r=%d pc=%04x n=%u\n",i,r,c.pc,n);
        assert(r==THERON_LOADED_ENTRY_INVALID);
        assert(!memcmp(&c,&before,sizeof c) && n==123); *v=old;
    }
    static const unsigned clocks[]={2,2,2,5,2,5,2,2,2,5,3,2,7,7};
    for(unsigned i=0;i<sizeof clocks/sizeof clocks[0];i++) {
        unsigned n=0;
        if(i==3u && have_rom) {
            uint8_t old=rom[0x1ff5]; rom[0x1ff5]^=1u;
            TheronV1ColdCpu before=c; n=123;
            assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
            assert(!memcmp(&c,&before,sizeof c) && n==123); rom[0x1ff5]=old;
        }
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=(i==12u ? THERON_LOADED_ENTRY_CALL : THERON_LOADED_ENTRY_STEP))
            fprintf(stderr,"first step %u pc=%04x r=%d n=%u\n",i,c.pc,r,n);
        assert(r==(i==12u ? THERON_LOADED_ENTRY_CALL : THERON_LOADED_ENTRY_STEP));
        assert(n==clocks[i]);
    }
    assert(c.pc==0x804b && c.sp==0xfa && bus.mpr[3]==0x81 &&
        bus.mpr[4]==0x84 && ram[0x1fb]==2 && ram[0x1fc]==0x80 &&
        ram[0x1fd]==0x13 && ram[0x1fe]==0x40 && ram[0x1ff]==0x84);
    /* Execute the real zero-page clear loop and the geometry/video calls
     * from the same loaded image. Stop at the first VBlank service. */
    unsigned steps=0;
    bool saw_clear=false,saw_geometry=false,saw_video=false;
    while(c.pc!=0xe07bu && steps++<10000u) {
        saw_clear|=c.pc==0x8211u;
        saw_geometry|=c.pc==0xe06fu;
        saw_video|=c.pc==0xe078u;
        unsigned n=0; uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r==THERON_LOADED_ENTRY_INVALID)
            fprintf(stderr,"first loaded service pc=%04x sp=%02x step=%u\n",pc,c.sp,steps);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
    }
    assert(c.pc==0xe07b && steps<10000u && saw_clear && saw_geometry && saw_video);
    assert(io_writes>0 && c.sp==0xf8 && ram[0x1f9]==0x49 &&
        ram[0x1fa]==0x80 && ram[0x1fb]==0x0b && ram[0x1fc]==0x80);
    /* Enter the real VBlank wait, including its nested IRQ-enable helper.
     * The test supplies the VBlank counter change normally made by IRQ1. */
    for(unsigned i=0;i<30u && c.pc!=0xe3c4u;i++) {
        unsigned n=0;
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n);
    }
    assert(c.pc==0xe3c4u);
    ++ram[0x241];
    unsigned n=0;
    for(unsigned i=0;i<8u && c.pc!=0x804au;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(c.pc==0x804au);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && c.pc==0x800cu);
    /* The next calls copy the actual resident table, then enter
     * CD_GET_DIR with the three real JSR frames still on the stack. */
    bool copied=false;
    for(unsigned i=0;i<100000u && c.pc!=0xe006u;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"after VBlank pc=%04x sp=%02x step=%u result=%d\n",pc,c.sp,i,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x824fu) {
            assert(n==17u+6u*32u);
            for(unsigned j=0;j<32u;j++) {
                uint8_t src,dst;
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x8257u+j),&src));
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(0x2780u+j),&dst));
                assert(src==dst);
            }
            copied=true;
        }
    }
    assert(c.pc==0xe006u && copied);
    static const uint8_t frames[]={0xe2,0x81,0x11,0x80,0x13,0x40};
    for(unsigned i=0;i<sizeof frames;i++)
        assert(ram[0x100u|(uint8_t)(c.sp+1u+i)]==frames[i]);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP &&
        c.pc==0xeb8fu && n==4u);
    for(unsigned i=0;i<20u && c.pc!=0xeff1u;i++)
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n);
    assert(c.pc==0xeff1u);
    /* The directory helper calls the shared System Card scratch save
     * and command-clear routines before entering the live CD controller. */
    for(unsigned i=0;i<100u && c.pc!=0xe900u;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"directory service pc=%04x sp=%02x step=%u result=%d\n",pc,c.sp,i,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
    }
    assert(c.pc==0xe900u);
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP);
    assert(c.pc==0xe903u);
    /* Original CUE INDEX 01 locations, resolved by the authenticated
     * run_theron_v1_cd_drive_test.py layout check (JP 72aeb5de...,
     * US 62a6b11f...). GET DIRECTORY mode 0 reports the track range. */
    static const uint32_t starts[2][19]={
        {0,3738,7109,19752,26510,32000,34675,48392,61231,68163,76760,87997,101790,109474,111975,125956,136426,168938,174973},
        {0,3234,6605,19416,26174,31664,34339,48056,60895,67827,76424,87661,101454,109138,111639,125620,136090,168602,174637}};
    TheronV1CdToc toc={.count=19,.leadout=jp?178045u:177559u};
    for(unsigned i=0;i<19;i++)
        toc.tracks[i]=(TheronV1CdTocTrack){i+1u,(i==1 || i==18)?4u:0u,starts[jp?0:1][i]};
    FILE *media_file=fopen(path,"rb"); assert(media_file && !fseek(media_file,0,SEEK_END));
    long media_size=ftell(media_file); assert(media_size>0 && !fseek(media_file,0,SEEK_SET));
    uint8_t *media_bytes=malloc((size_t)media_size); assert(media_bytes);
    assert(fread(media_bytes,1,(size_t)media_size,media_file)==(size_t)media_size);
    fclose(media_file);
    TheronV1CdMedia *media=theron_v1_cd_media_open(media_bytes,(size_t)media_size,
        jp?THERON_TRACK02_MD5_JP_BIN:THERON_TRACK02_MD5_US_BIN);
    TheronV1GameRamIrqSource ram_irq_source={0};
    assert(theron_v1_native_game_ram_irq_source(media_bytes,(size_t)media_size,
        jp ? THERON_TRACK02_MD5_JP_BIN : THERON_TRACK02_MD5_US_BIN,&ram_irq_source));
    free(media_bytes); assert(media);
    TheronV1CdDrive drive;
    assert(theron_v1_cd_drive_bind(&drive,media,&toc));
    /* The reset's $E17C copies the Track 02 origin into the System Card
     * address table. The focused fixture starts after that earlier reset. */
    for(unsigned i=0;i<3u;i++)
        assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x2274u+i),
            (uint8_t)(toc.tracks[1].start_lba>>(8u*(2u-i)))));
    directory_drive=&drive;
    directory_cpu=&c;
    for(unsigned i=0;i<200u && c.pc!=0xe913u && c.pc!=0xe95au;i++) {
        assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_STEP && n);
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
    }
    assert(c.pc==0xe913u || c.pc==0xe95au);
    /* The directory stack must remain owned across the controller handoff. */
    uint8_t *stack_byte=&ram[0x100u|(uint8_t)(c.sp+1u)], old=*stack_byte;
    *stack_byte^=1u;
    TheronV1ColdCpu before=c;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&before,sizeof c)); *stack_byte=old;
    assert(theron_v1_cd_drive_advance(&drive,0));
    bool sent=false, data=false;
    for(unsigned i=0;i<2000000u && c.pc!=0xe9c4u;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"directory handshake pc=%04x sp=%02x step=%u result=%d cycles=%u phase=%d\n",
                pc,c.sp,i,r,n,drive.phase);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
        sent|=drive.command_size>=6 && drive.command[0]==0xde;
        data|=drive.phase==THERON_CD_DATA_IN;
    }
    assert(c.pc==0xe9c4u && sent && data);
    uint8_t expected[4]; unsigned getdir_count=0;
    assert(drive.sector_len==sizeof expected);
    memcpy(expected,drive.sector,sizeof expected);
    /* Finish status/message and return from GET DIRECTORY through the
     * BIOS wrapper. Stop before the next video device call. */
    for(unsigned i=0;i<10000u && c.pc!=0x81e3u;i++) {
        uint16_t pc=c.pc;
        uint8_t lo=0,hi=0;
        if(pc==0xea50u) {
            assert(getdir_count<sizeof expected && c.a==expected[getdir_count]);
            assert(theron_v1_scene_cold_bus_read(&bus,0x20fa,&lo));
            assert(theron_v1_scene_cold_bus_read(&bus,0x20fb,&hi));
        }
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"directory return pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0xea50u) {
            uint8_t value;
            assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(lo|((uint16_t)hi<<8)),&value));
            assert(value==expected[getdir_count++]);
        }
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
    }
    assert(c.pc==0x81e3u && drive.phase==THERON_CD_BUS_FREE && !drive.unsupported);
    assert(getdir_count==sizeof expected);
    /* The next startup call runs the resident VDC register table.
     * Route the actual bus writes to the live VDC/VCE owners. */
    uint8_t table_lo,table_hi;
    assert(theron_v1_scene_cold_bus_read(&bus,0x8013,&table_lo));
    assert(theron_v1_scene_cold_bus_read(&bus,0x8014,&table_hi));
    uint16_t table=(uint16_t)((table_lo|((uint16_t)table_hi<<8))+0x20u);
    for(unsigned i=0;i<sizeof directory_table;i++)
        assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(table+i),&directory_table[i]));
    theron_v1_vdc_device_init(&directory_vdc);
    theron_v1_vce_palette_init(&directory_vce);
    directory_display=(TheronV1VdcDisplayClock){.device=&directory_vdc};
    directory_control=0; directory_vdc_writes=0;
    assert(theron_v1_scene_physical_video_io_bind(&directory_video,&bus,&directory_display,
        &directory_vce,&directory_control,NULL,NULL,NULL));
    directory_video_active=true; directory_table_active=true;
    bool entered_vdc=false;
    for(unsigned i=0;i<2000u && c.pc!=0x8015u;i++) {
        uint16_t pc=c.pc;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"directory VDC pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x8012u) {
            assert(c.pc==0x83edu || c.pc==0x83b8u);
            entered_vdc=true;
        }
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
        assert(theron_v1_vdc_display_dma_advance(&directory_display,(uint64_t)n*3u,directory_control));
    }
    assert(entered_vdc && c.pc==0x8015u && directory_control==4u);
    assert(directory_vdc_writes==sizeof directory_table);
    directory_table_active=false;
    /* Execute the real nested bank-switch/video initialization, retaining
     * the $8017 and $805D/$8081 return frames until their respective RTS. */
    bool switched=false, entered_init=false, nested=false, returned=false;
    for(unsigned i=0;i<20000u && c.pc!=0x8018u;i++) {
        uint16_t pc=c.pc; uint8_t prior_mpr=bus.mpr[2], prior_sp=c.sp;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if((r!=THERON_LOADED_ENTRY_STEP && r!=THERON_LOADED_ENTRY_CALL) || !n)
            fprintf(stderr,"video init pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
        assert((r==THERON_LOADED_ENTRY_STEP || r==THERON_LOADED_ENTRY_CALL) && n);
        if(pc==0x805au) {
            assert(prior_mpr==0x80 && bus.mpr[2]==0x82); switched=true;
        }
        if(pc==0x805cu) {
            assert(r==THERON_LOADED_ENTRY_CALL && c.pc==0x8066 && c.sp==(uint8_t)(prior_sp-2u));
            entered_init=true;
        }
        if(pc==0x8080u) {
            assert(c.pc==0x8084 && c.sp==(uint8_t)(prior_sp-2u)); nested=true;
        }
        if(pc==0x8063u) {
            assert(prior_mpr==0x82 && bus.mpr[2]==0x80); returned=true;
        }
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
        assert(theron_v1_vdc_display_dma_advance(&directory_display,(uint64_t)n*3u,directory_control));
    }
    assert(c.pc==0x8018u && switched && entered_init && nested && returned && bus.mpr[2]==0x80);
    /* The earlier stage-2 CD_READ loaded $2000 onward from Track 02
     * sector $3E1. Restore its authentic $3000 sector in this focused
     * first-CD_EXEC fixture, which begins after that earlier read. */
    FILE *stage2=fopen(path,"rb"); assert(stage2);
    assert(!fseek(stage2,(long)((jp?224u:225u)+0x3e3u)*2352L+16L,SEEK_SET));
    uint8_t sector[2048]; assert(fread(sector,1,sizeof sector,stage2)==sizeof sector);
    fclose(stage2);
    for(unsigned i=0;i<sizeof sector;i++)
        assert(theron_v1_scene_cold_bus_write(&bus,(uint16_t)(0x3000u+i),sector[i]));
    bool clear_zero=false,clear_ff=false,ram_call=false;
    for(unsigned i=0;i<64u && c.pc!=0x801bu;i++) {
        uint16_t pc=c.pc; uint8_t old_sp=c.sp;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"RAM init pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x8018u) {
            assert(c.pc==0x3172u && c.sp==(uint8_t)(old_sp-2u)); ram_call=true;
        }
        if(pc==0x3184u || pc==0x3190u) {
            uint16_t start=pc==0x3184u ? 0x307au : 0x30a3u;
            unsigned length=pc==0x3184u ? 41u : 80u;
            for(unsigned j=0;j<length;j++) {
                uint8_t v;
                assert(theron_v1_scene_cold_bus_read(&bus,(uint16_t)(start+j),&v));
                assert(v==(pc==0x3184u ? 0u : 0xffu));
            }
            if(pc==0x3184u) clear_zero=true; else clear_ff=true;
        }
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
        assert(theron_v1_vdc_display_dma_advance(&directory_display,(uint64_t)n*3u,directory_control));
    }
    assert(c.pc==0x801bu && ram_call && clear_zero && clear_ff);
    /* The next source call enters the resident $810B geometry wrapper.
     * Its System Card helper must return through the actual $801D frame. */
    bool geometry_call=false,system_geometry=false,geometry_return=false;
    for(unsigned i=0;i<256u && c.pc!=0x801eu;i++) {
        uint16_t pc=c.pc; uint8_t old_sp=c.sp;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"geometry pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x801bu) {
            assert(c.pc==0x810bu && c.sp==(uint8_t)(old_sp-2u)); geometry_call=true;
        }
        if(pc==0x810du) {
            assert(c.pc==0xe069u && c.sp==(uint8_t)(old_sp-2u)); system_geometry=true;
        }
        if(pc==0x8110u) {
            assert(c.pc==0x801eu && c.sp==(uint8_t)(old_sp+2u)); geometry_return=true;
        }
        assert(theron_v1_cd_drive_advance(&drive,(uint64_t)n*3u));
        assert(theron_v1_vdc_display_dma_advance(&directory_display,(uint64_t)n*3u,directory_control));
    }
    assert(c.pc==0x801eu && geometry_call && system_geometry && geometry_return);
    /* Start the scan/audio owners at a frame boundary for this focused
     * post-geometry fixture. VBlank is generated by the display clock and
     * acknowledged by the actual System Card IRQ1 owner. */
    theron_v1_scene_physical_pad_bind(&directory_pad,0,NULL,NULL,NULL);
    assert(theron_v1_vdc_display_frame_begin(&directory_display,&directory_vdc));
    TheronV1HostLineClock line={0};
    TheronV1AdpcmSchedule audio={0};
    TheronV1HostAudioClockBridge clock={0};
    assert(theron_v1_host_line_clock_bind(&line,&directory_display,&directory_control,
        0,0,directory_scan,NULL));
    /* The focused scan frame starts at the current CD master epoch. */
    line.master.elapsed_master=drive.now;
    assert(theron_v1_host_line_clock_attach_cd(&line,&drive));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    TheronV1NativeResetIrqEntry irq={0};
    uint8_t previous=c.p;
    bool irq_active=false, serviced=false, wait_call=false;
    for(unsigned i=0;i<200000u && c.pc!=0x8021u;i++) {
        if(line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        if(!irq_active) {
            TheronV1CpuIrqSample sample={.previous_p=previous,.mask_delay=2,
                .pending=directory_display.irq_asserted ? 2u : 0u};
            if(theron_v1_cpu_irq_vector(sample)==0xfff8u) {
                irq=(TheronV1NativeResetIrqEntry){0};
                assert(theron_v1_native_irq1_enter_live(&bus,&c,&clock,
                    THERON_CPU_CLOCK_HIGH,sample,&irq,8));
                irq_active=true;
            }
        }
        if(irq_active) {
            int r=theron_v1_native_irq1_step_live(&bus,&c,&clock,
                THERON_CPU_CLOCK_HIGH,&irq,8);
            if(r<0) fprintf(stderr,"VBlank IRQ pc=%04x result=%d\n",c.pc,r);
            assert(r>=0);
            if(r==1) {
                assert(irq.completed && !irq.dispatched);
                irq_active=false; serviced=true; previous=c.p;
            }
        } else {
            uint8_t p=c.p; uint16_t pc=c.pc;
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
            if(r!=THERON_LOADED_ENTRY_STEP || !n)
                fprintf(stderr,"VBlank wait pc=%04x sp=%02x result=%d\n",pc,c.sp,r);
            assert(r==THERON_LOADED_ENTRY_STEP && n);
            if(pc==0x801eu) { assert(c.pc==0xe07bu); wait_call=true; }
            previous=p;
            uint64_t remaining=(uint64_t)n*3u;
            while(remaining) {
                uint64_t used=0;
                TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(&clock,remaining,8,&used);
                assert(used<=remaining); remaining-=used;
                if(z==THERON_V1_CLOCK_BRIDGE_FRAME)
                    assert(theron_v1_host_audio_clock_next_frame(&clock));
                else assert(z==THERON_V1_CLOCK_BRIDGE_ADVANCED && !remaining);
            }
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(c.pc==0x8021u && wait_call && serviced && !irq_active);
    /* The absent expansion-card probe uses the source-owned System Card
     * probe and returns to the loaded setup call, with the original frame. */
    bool probe=false, absent=false, probe_returned=false;
    for(unsigned i=0;i<256u && c.pc!=0x383eu;i++) {
        uint16_t pc=c.pc; uint8_t sp=c.sp; n=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"post VBlank pc=%04x sp=%02x result=%d cycles=%u\n",pc,sp,r,n);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x8021u) {
            assert(c.pc==0x82f6u && c.sp==(uint8_t)(sp-2u) && n==7u);
            probe=true;
        }
        if(pc==0x8329u) absent=true;
        if(pc==0x483eu) assert(c.pc==0x383eu && c.sp==(uint8_t)(sp-2u));
        if(pc==0x832fu) {
            assert(c.pc==0x8024u && c.sp==(uint8_t)(sp+2u) && n==7u);
            probe_returned=true;
        }
        entry_clock_advance(&clock,n);
    }
    assert(c.pc==0x383eu && probe && absent && probe_returned && c.sp==0xf9u);
    assert(ram[0x1fau]==0x40u && ram[0x1fbu]==0x48u &&
        ram[0x1fcu]==0xbbu && ram[0x1fdu]==0x40u);
    /* The inherited $383E helper patches its transfer source, copies the
     * live eight-byte descriptor into BIOS workspace, and calls CD_READ.
     * Stop at the external service with the real JSR frame installed. */
    uint8_t *opcode=ram+0x183eu, saved=*opcode;
    TheronV1ColdCpu transfer_before=c;
    *opcode^=1u; n=123;
    assert(theron_v1_native_loaded_entry_step(&bus,&c,&n)==THERON_LOADED_ENTRY_INVALID);
    assert(!memcmp(&c,&transfer_before,sizeof c) && n==0u);
    *opcode=saved;
    bool patched=false, copied_descriptor=false, nested_return=false;
    for(unsigned i=0;i<32u && c.pc!=0xe009u;i++) {
        uint16_t pc=c.pc; uint8_t sp=c.sp; n=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&bus,&c,&n);
        if(r!=THERON_LOADED_ENTRY_STEP || !n)
            fprintf(stderr,"transfer pc=%04x sp=%02x result=%d cycles=%u\n",pc,sp,r,n);
        assert(r==THERON_LOADED_ENTRY_STEP && n);
        if(pc==0x384fu) {
            assert(ram[0x1837u]==0x1eu && ram[0x1838u]==0x20u);
            patched=true;
        }
        if(pc==0x3836u) {
            assert(n==65u && !memcmp(ram+0xf8u,ram+0x1eu,8u));
            copied_descriptor=true;
        }
        if(pc==0x3854u) {
            assert(c.pc==0x3840u && c.sp==(uint8_t)(sp+2u));
            nested_return=true;
        }
        entry_clock_advance(&clock,n);
    }
    assert(c.pc==0xe009u && c.sp==0xf7u && patched && copied_descriptor && nested_return);
    assert(ram[0x1f8u]==0x42u && ram[0x1f9u]==0x38u &&
        ram[0x1fau]==0x40u && ram[0x1fbu]==0x48u);
    /* The same live CD bus, scan clock and IRQ owners take over the
     * source CD_READ. Bind the timed owner to the already executed CPU. */
    TheronV1SceneColdHost host={.bus=bus,.cpu=c,.bound=true};
    TheronV1ColdStage2Timed timed={0};
    TheronV1ColdCpu bind_cpu=host.cpu;
    host.cpu.pc=0x4002u;
    assert(theron_v1_cold_stage2_timed_bind(&timed,&host,&clock));
    host.cpu=bind_cpu; timed.service_wait=true;
    TheronV1NativeCdCoordinator cd_owner={0};
    assert(theron_v1_native_cd_begin(&cd_owner,&timed));
    uint8_t prev=host.cpu.p;
    bool complete=false;
    for(unsigned i=0;i<20000000u;i++) {
        if(line.between_frames) assert(theron_v1_cold_stage2_timed_next_frame(&timed));
        TheronV1CpuIrqSample sample={.previous_p=prev,.mask_delay=2,
            .pending=(uint8_t)((directory_display.irq_asserted?2u:0u)|
                (theron_v1_cd_drive_irq_pending(&drive)?1u:0u))};
        uint8_t p=host.cpu.p;
        bool instruction=!timed.pending_master && !cd_owner.irq_active;
        uint16_t vector=0;
        TheronV1NativeCdResult r=theron_v1_native_cd_step(&cd_owner,
            THERON_CPU_CLOCK_HIGH,sample,8,&vector);
        if(instruction) prev=p;
        if(r==THERON_NATIVE_CD_FRAME) {
            assert(theron_v1_cold_stage2_timed_next_frame(&timed));
        } else if(r==THERON_NATIVE_CD_READY) {
            complete=true; break;
        } else if(r==THERON_NATIVE_CD_IRQ_EXTERNAL && !vector && host.cpu.pc==0x3b36u) {
            TheronV1GameRamIrq irq={0}; bool graphics=false, done=false;
            assert(theron_v1_native_game_ram_irq_begin(&irq,&ram_irq_source,&host));
            for(unsigned k=0;k<200000u && !done;k++) {
                unsigned cycles=0;
                if(graphics && host.cpu.pc!=0x3b47u) {
                    if(theron_v1_native_irq_vdc_tail_owns(&host.bus,&host.cpu))
                        assert(theron_v1_native_irq_vdc_step(&host.bus,&host.cpu,&cycles));
                    else if((host.cpu.pc>=0x4943u && host.cpu.pc<=0x4a08u) ||
                        theron_v1_native_irq_scene_owns(&host.bus,&host.cpu))
                        assert(theron_v1_native_irq_graphics_step(&host.bus,&host.cpu,&cycles));
                    else {
                        TheronV1LoadedEntryResult q=theron_v1_native_loaded_entry_step(
                            &host.bus,&host.cpu,&cycles);
                        if(q!=THERON_LOADED_ENTRY_STEP)
                            fprintf(stderr,"RAM IRQ child pc=%04x result=%d\n",host.cpu.pc,q);
                        assert(q==THERON_LOADED_ENTRY_STEP);
                    }
                } else {
                    graphics=false;
                    TheronV1GameRamIrqResult q=theron_v1_native_game_ram_irq_step(
                        &irq,&host.bus,&host.cpu,&cycles);
                    assert(q!=THERON_GAME_RAM_IRQ_INVALID);
                    graphics=q==THERON_GAME_RAM_IRQ_CALL;
                    done=q==THERON_GAME_RAM_IRQ_RETURN;
                }
                assert(cycles); entry_clock_advance(&clock,cycles);
            }
            assert(done && theron_v1_native_cd_irq_resume(&cd_owner));
            prev=host.cpu.p;
        } else if(r!=THERON_NATIVE_CD_STEP) {
            fprintf(stderr,"composed CD r=%d pc=%04x sp=%02x vec=%04x phase=%u drive=%d\n",
                r,host.cpu.pc,host.cpu.sp,vector,timed.cd_prefix_phase,drive.phase);
            assert(r==THERON_NATIVE_CD_STEP);
        }
        int16_t stereo[THERON_V1_ADPCM_MIX_MAX*2];
        while(audio.pending) assert(theron_v1_adpcm_schedule_mix(&audio,stereo,THERON_V1_ADPCM_MIX_MAX));
    }
    assert(complete && host.cpu.pc==0x3843u && host.cpu.sp==0xf9u &&
        drive.phase==THERON_CD_BUS_FREE && !drive.unsupported);
    assert(drive.active_start==toc.tracks[1].start_lba);
    assert(drive.next_lba==drive.active_start+0x400u);
    uint8_t expected_sector[2048];
    assert(theron_v1_cd_media_read_sector(media,0x3ffu,expected_sector));
    assert(!memcmp(ram+0x800u,expected_sector,sizeof expected_sector));
    c=host.cpu;
    unsigned resumed=0;
    for(unsigned i=0;i<12u && c.pc!=0x4841u;i++) {
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++resumed;
    }
    assert(c.pc==0x4841u && c.sp==0xfbu && resumed);
    /* Return to the live $40BC caller and execute its clear routine.
     * The next source-owned handoff is the $40CC JSR $4AF7. */
    unsigned post_steps=0;
    for(unsigned i=0;i<10000u && c.pc!=0x40ccu;i++) {
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"post CD return pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++post_steps;
    }
    assert(c.pc==0x40ccu && c.sp==0xfdu && post_steps);
    /* The bank setup returns to the next System Card video call. */
    for(unsigned i=0;i<16u && c.pc!=0x40cfu;i++) {
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"post bank setup pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
    }
    assert(c.pc==0x40cfu && c.sp==0xfdu && host.bus.mpr[3]==0x81u);
    /* The next JSR enters the System Card's real pad scan. With no
     * physical button held, it returns to the caller at $40D2. */
    unsigned pad_steps=0;
    bool entered_pad=false;
    for(unsigned i=0;i<1000u && c.pc!=0x40d2u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"post CD pad pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        if(c.pc==0xe063u) entered_pad=true;
        entry_clock_advance(&clock,cycles);
        ++pad_steps;
    }
    assert(entered_pad && pad_steps && c.pc==0x40d2u && c.sp==0xfdu);
    /* The idle scan dispatches from the live stage stream pointer. */
    unsigned dispatch_steps=0;
    for(unsigned i=0;i<16u && c.pc!=0x40e1u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"post CD dispatch pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++dispatch_steps;
    }
    assert(dispatch_steps && c.pc==0x40e1u && c.sp==0xfdu);
    unsigned dispatch_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&dispatch_cycles)==
        THERON_LOADED_ENTRY_STEP && dispatch_cycles);
    /* The original first stream entry selects stage zero. Its nested
     * reader advances the live stream pointer before the next pad scan. */
    assert(c.pc==0x41c5u && c.sp==0xfdu);
    entry_clock_advance(&clock,dispatch_cycles);
    uint16_t stream=(uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8));
    uint8_t next_lo,next_hi;
    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(stream+1u),&next_lo));
    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(stream+2u),&next_hi));
    unsigned stage_steps=0;
    for(unsigned i=0;i<64u && c.pc!=0x40ccu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"post CD stage pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++stage_steps;
    }
    assert(stage_steps && c.pc==0x40ccu && c.sp==0xfdu);
    assert((uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8))==
        (uint16_t)(next_lo|((uint16_t)next_hi<<8)));
    /* Follow the actual idle-pad scan and live stage stream until the
     * next distinct source owner is selected. */
    unsigned stages=0;
    for(unsigned i=0;i<20000u && c.pc!=0x40e1u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"next startup pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        if(c.pc==0x41c5u) ++stages;
    }
    assert(c.pc==0x40e1u && c.sp==0xfdu);
    unsigned next_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&next_cycles)==
        THERON_LOADED_ENTRY_STEP && next_cycles);
    assert(!stages && c.pc==0x41cbu && c.sp==0xfdu);
    entry_clock_advance(&clock,next_cycles);
    unsigned compare_steps=0;
    for(unsigned i=0;i<128u && c.pc!=0x40ccu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"next stage compare pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++compare_steps;
    }
    assert(compare_steps && c.pc==0x40ccu && c.sp==0xfdu);
    unsigned scan_steps=0;
    for(unsigned i=0;i<2000u && c.pc!=0x40e1u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"next stream pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++scan_steps;
    }
    assert(scan_steps && c.pc==0x40e1u && c.sp==0xfdu);
    unsigned target_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&target_cycles)==
        THERON_LOADED_ENTRY_STEP && target_cycles);
    assert(c.pc==0x4319u && c.sp==0xfdu);
    entry_clock_advance(&clock,target_cycles);
    unsigned call_steps=0;
    for(unsigned i=0;i<32u && c.pc!=0x4328u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"stream trampoline pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++call_steps;
    }
    assert(call_steps && c.pc==0x4328u && c.sp==0xf9u);
    unsigned jump_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&jump_cycles)==
        THERON_LOADED_ENTRY_STEP && jump_cycles);
    assert(c.pc==0x6138u && c.sp==0xf9u && host.bus.mpr[3]==0x81u);
    entry_clock_advance(&clock,jump_cycles);
    unsigned install_steps=0;
    for(unsigned i=0;i<64u && c.pc!=0x40ccu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"stream install pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++install_steps;
    }
    assert(install_steps && c.pc==0x40ccu && c.sp==0xfdu);
    uint8_t retry[3];
    for(unsigned i=0;i<3;i++)
        assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(0x40d9u+i),&retry[i]));
    assert(retry[0]==0x4cu && retry[1]==0x48u && retry[2]==0x61u);
    /* The idle pad bypasses the installed retry jump. The live stream
     * pointer is preserved for the following indexed dispatch. */
    uint16_t before_restart=(uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8));
    unsigned restart_steps=0;
    bool entered_restart=false;
    for(unsigned i=0;i<2000u && c.pc!=0x40dcu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"stream restart pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        if(c.pc==0x6148u) entered_restart=true;
        entry_clock_advance(&clock,cycles);
        ++restart_steps;
    }
    assert(!entered_restart && restart_steps && c.pc==0x40dcu && c.sp==0xfdu);
    assert((uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8))==before_restart);
    for(unsigned i=0;i<3;i++)
        assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(0x40d9u+i),&retry[i]));
    assert(retry[0]==0x4cu && retry[1]==0x48u && retry[2]==0x61u);
    unsigned dispatch_next=0;
    for(unsigned i=0;i<8u && c.pc!=0x40e1u;i++) {
        unsigned cycles=0;
        assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles)==
            THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++dispatch_next;
    }
    assert(dispatch_next && c.pc==0x40e1u && c.sp==0xfdu);
    unsigned fourth_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&fourth_cycles)==
        THERON_LOADED_ENTRY_STEP && fourth_cycles);
    assert(c.pc==0x4291u && c.sp==0xfdu);
    entry_clock_advance(&clock,fourth_cycles);
    uint16_t idle_stream=(uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8));
    uint8_t idle_index,idle_lo,idle_hi;
    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(idle_stream+1u),&idle_index));
    uint16_t idle_table=(uint16_t)(0x6800u+(uint8_t)(idle_index<<1));
    assert(theron_v1_scene_cold_bus_read(&host.bus,idle_table,&idle_lo));
    assert(theron_v1_scene_cold_bus_read(&host.bus,(uint16_t)(idle_table+1u),&idle_hi));
    unsigned idle_steps=0;
    for(unsigned i=0;i<64u && c.pc!=0x40ccu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"stream idle call pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++idle_steps;
    }
    assert(idle_steps && c.pc==0x40ccu && c.sp==0xf7u);
    assert(ram[0x1cu]==idle_lo && ram[0x1du]==idle_hi);
    assert(ram[0x1f8u]==0xbcu && ram[0x1f9u]==0x42u);
    /* The indexed cursor call invokes the same pad scan with its
     * continuation and saved stream pointer still on the stack. */
    unsigned nested_scan=0;
    for(unsigned i=0;i<2000u && c.pc!=0x40d2u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested scan pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++nested_scan;
    }
    assert(nested_scan && c.pc==0x40d2u && c.sp==0xf7u);
    unsigned nested_dispatch=0;
    for(unsigned i=0;i<8u && c.pc!=0x40e1u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested dispatch pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++nested_dispatch;
    }
    assert(nested_dispatch && c.pc==0x40e1u && c.sp==0xf7u);
    unsigned nested_jump=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&nested_jump)==
        THERON_LOADED_ENTRY_STEP && nested_jump);
    assert(c.pc==0x4214u && c.sp==0xf7u);
    entry_clock_advance(&clock,nested_jump);
    unsigned tile_steps=0;
    for(unsigned i=0;i<32u && c.pc!=0x421fu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested tile pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++tile_steps;
    }
    assert(tile_steps && c.pc==0x421fu && c.sp==0xf5u);
    assert(ram[0x1f6u]==0x18u && ram[0x1f7u]==0x42u &&
        ram[0x1f8u]==0xbcu && ram[0x1f9u]==0x42u);
    unsigned tile_call=0;
    for(unsigned i=0;i<32u && c.pc!=0x4f5eu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested tile call pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++tile_call;
    }
    assert(tile_call && c.pc==0x4f5eu && c.sp==0xf3u);
    assert(ram[0x1f4u]==0x2fu && ram[0x1f5u]==0x42u);
    /* The tile helper loads the work-record offset and calls the shared
     * transfer routine with the nested stage frame still on the stack. */
    /* Replay the observed $4842 nested entry against authentic mapped source. */
    {
        uint8_t saved_ram[sizeof ram],old_tile,lo,hi,expected;
        memcpy(saved_ram,ram,sizeof ram);
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x4ec2,&old_tile));
        static const uint8_t live_frame[]={0xbc,0x42,0x9c,0x42,0x60,0x3e,0x1d,0x40};
        memcpy(ram+0x1f8u,live_frame,sizeof live_frame);
        TheronV1ColdCpu probe=c;
        probe.pc=0x4842; probe.sp=0xf7; probe.p=0; probe.a=0x72; probe.x=0x72;
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x201c,&lo));
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x201d,&hi));
        assert(theron_v1_scene_cold_bus_read(&host.bus,
            (uint16_t)((lo|((uint16_t)hi<<8))+(uint8_t)(probe.y+1u)),&expected));
        static const unsigned expected_cycles[]={2,7,5,7};
        for(unsigned i=0;i<4;i++) {
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(&host.bus,&probe,&cycles)==
                THERON_LOADED_ENTRY_STEP && cycles==expected_cycles[i]);
        }
        assert(probe.pc==0x4be7u && probe.sp==0xf5u && probe.a==expected);
        assert(ram[0x1f6u]==0x4au && ram[0x1f7u]==0x48u);
        unsigned direct_steps=0;
        for(unsigned i=0;i<20000u && probe.pc!=0x484bu;i++) {
            unsigned cycles=0;
            uint16_t before_pc=probe.pc;
            if(before_pc==0x37a0u) {
                uint8_t opcode;
                assert(theron_v1_scene_cold_bus_read(&host.bus,0x37a0,&opcode));
                assert(opcode==0x20u);
                assert(theron_v1_scene_cold_bus_write(&host.bus,0x37a0,0x21u));
                assert(theron_v1_native_loaded_entry_step(&host.bus,&probe,&cycles)==
                    THERON_LOADED_ENTRY_INVALID);
                assert(theron_v1_scene_cold_bus_write(&host.bus,0x37a0,opcode));
            }
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                &host.bus,&probe,&cycles);
            if(before_pc==0x4be7u) assert(cycles==6u);
            if(before_pc==0x4be9u || before_pc==0x4bfau || before_pc==0x37a0u)
                assert(cycles==7u);
            if(r!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"direct writer pc=%04x sp=%02x result=%d\n",
                    probe.pc,probe.sp,r);
            assert(r==THERON_LOADED_ENTRY_STEP && cycles);
            ++direct_steps;
        }
        assert(direct_steps && probe.pc==0x484bu && probe.sp==0xf7u);
        /* The real return continues through the stage-index advance. */
        uint16_t before_stream=(uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8));
        for(unsigned i=0;i<16u && probe.pc!=0x40ccu;i++) {
            unsigned cycles=0;
            TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(
                &host.bus,&probe,&cycles);
            if(r!=THERON_LOADED_ENTRY_STEP)
                fprintf(stderr,"stage advance pc=%04x sp=%02x result=%d\n",
                    probe.pc,probe.sp,r);
            assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        }
        assert(probe.pc==0x40ccu && probe.sp==0xf7u);
        assert((uint16_t)(ram[0x1cu]|((uint16_t)ram[0x1du]<<8))==
            (uint16_t)(before_stream+2u));

        uint8_t tile;
        assert(theron_v1_scene_cold_bus_read(&host.bus,0x4ec2,&tile) && tile==expected);
        assert(theron_v1_scene_cold_bus_write(&host.bus,0x4ec2,old_tile));
        probe.pc=0x4842; probe.sp=0xf7;
        ram[0x1f8u]^=1u;
        unsigned rejected=0;
        assert(theron_v1_native_loaded_entry_step(&host.bus,&probe,&rejected)==
            THERON_LOADED_ENTRY_INVALID);
        memcpy(ram,saved_ram,sizeof ram);
    }
    unsigned transfer_prefix=0;
    for(unsigned i=0;i<8u && c.pc!=0x3114u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"tile transfer pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++transfer_prefix;
    }
    assert(transfer_prefix && c.pc==0x3114u && c.sp==0xf1u);
    assert(ram[0x1f2u]==0x64u && ram[0x1f3u]==0x4fu &&
        ram[0x1f4u]==0x2fu && ram[0x1f5u]==0x42u);
    /* Run the source transfer setup up to its indexed jump. */
    unsigned transfer_steps=0;
    for(unsigned i=0;i<64u && c.pc!=0x313fu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"tile mapper pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++transfer_steps;
    }
    assert(transfer_steps && c.pc==0x313fu);
    unsigned map_cycles=0;
    assert(theron_v1_native_loaded_entry_step(&host.bus,&c,&map_cycles)==
        THERON_LOADED_ENTRY_STEP && map_cycles);
    assert(c.pc==0x329bu && c.x==4u && c.sp==0xebu);
    entry_clock_advance(&clock,map_cycles);
    unsigned map_steps=0;
    for(unsigned i=0;i<32u && c.pc!=0x32ddu;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested mapper pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++map_steps;
    }
    assert(map_steps && c.pc==0x32ddu);
    unsigned map_call=0;
    for(unsigned i=0;i<8u && c.pc!=0x3206u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"nested mapper call pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++map_call;
    }
    assert(map_call && c.pc==0x3206u && c.sp==0xe7u);
    assert(ram[0x1e8u]==0xdfu && ram[0x1e9u]==0x32u);
    unsigned map_service=0;
    for(unsigned i=0;i<32u && c.pc!=0x32e0u;i++) {
        assert((c.p&4u) || (!directory_display.irq_asserted &&
            !theron_v1_cd_drive_irq_pending(&drive)));
        unsigned cycles=0;
        TheronV1LoadedEntryResult r=theron_v1_native_loaded_entry_step(&host.bus,&c,&cycles);
        if(r!=THERON_LOADED_ENTRY_STEP)
            fprintf(stderr,"tile mapper service pc=%04x sp=%02x result=%d\n",c.pc,c.sp,r);
        assert(r==THERON_LOADED_ENTRY_STEP && cycles);
        entry_clock_advance(&clock,cycles);
        ++map_service;
    }
    assert(map_service && c.pc==0x32e0u && c.sp==0xe9u);
    directory_video_active=false;
    directory_cpu=NULL; directory_drive=NULL;
    theron_v1_cd_media_close(media);

}

int main(int argc,char **argv)
{
    if(argc!=3) return 77;
    const char *syscard=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if(syscard) {
        FILE *f=fopen(syscard,"rb"); assert(f && !fseek(f,0,SEEK_END));
        long size=ftell(f);
        assert(size==(long)sizeof rom || size==(long)sizeof rom+512L);
        assert(!fseek(f,size-(long)sizeof rom,SEEK_SET) && fread(rom,1,sizeof rom,f)==sizeof rom);
        fclose(f); have_rom=true;
    }
    for(unsigned slot=0;slot<=6;slot++) run(argv[1],slot,strcmp(argv[2],"jp")==0);
    first_exec_entry(argv[1],strcmp(argv[2],"jp")==0);
    puts("original save boot prefixes: PASS");
    return 0;
}
