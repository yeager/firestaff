/* Include the bridge implementation to exercise fragment arbitration
 * without adding a production debugging API. Link against firestaff_theron. */
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>

typedef struct { uint8_t mask,status,cd_mask,cd_status; } TestIo;
static bool rd(void *ctx,uint32_t a,uint8_t *v)
{
    TestIo *io=ctx;
    if (a==0x1ff402u) *v=io->mask;
    else if (a==0x1ff403u) *v=io->status;
    else if (a==0x1ff802u) *v=io->cd_mask;
    else if (a==0x1ff803u) *v=io->cd_status;
    else if (a==0x1fe000u) *v=0x20;
    else if (a>=0x1fe000u && a<=0x1fffffu) *v=0;
    else return false;
    return true;
}
static bool wr(void *ctx,uint32_t a,uint8_t v)
{
    TestIo *io=ctx;
    if (a==0x1ff802u) io->cd_mask=v;
    return a>=0x1fe000u && a<=0x1fffffu;
}
static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flag)
{ (void)ctx; (void)event; (void)line; (void)flag; return true; }
int main(void)
{
    static uint8_t rom[THERON_COLD_BUS_ROM_BYTES],ram[8192],cd[262144],backup[2048];
    const char *path=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,512,SEEK_SET));
    assert(fread(rom,1,sizeof rom,f)==sizeof rom && fgetc(f)==EOF); fclose(f);
    /* Source vector and CLI must be the genuine System Card instructions. */
    assert(rom[0x1ff8]==0x70 && rom[0x1ff9]==0xe8 &&
        rom[0x1ff6]==0x36 && rom[0x1ff7]==0xe7 &&
        rom[0x7bf]==0x58 && rom[0x7c2]==0x8d);
    TestIo io={.mask=5,.status=2,.cd_mask=0x40,.cd_status=0x40};
    const uint8_t mpr[]={0xff,0xf8,0x80,0x81,0x69,0x6a,0x6b,0};
    TheronV1SceneColdBusStorage storage={ram,sizeof ram,cd,sizeof cd,backup,sizeof backup,
        rom,sizeof rom,rd,wr,&io};
    static TheronV1NativeBootBridge b;
    TheronV1SceneColdHost *h=&b.stage.runtime.host;
    assert(theron_v1_scene_cold_bus_bind(&h->bus,&storage,mpr,false)); h->bound=true;
    Theron_V1_VdcDevice vdc={0}; TheronV1VdcDisplayClock display={0};
    TheronV1VcePalettePorts vce={0}; TheronV1AdpcmSchedule audio={0};
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    uint8_t control=0;
    theron_v1_vdc_device_init(&vdc); theron_v1_vce_palette_init(&vce);
    assert(theron_v1_vdc_display_frame_begin(&display,&vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    b.stage.stage2.host=h; b.stage.stage2.audio=&clock; b.speed=THERON_CPU_CLOCK_HIGH;
    /* Run the real System Card IRQ2 handler to its post-CLI instruction.
     * The sampled IRQ1 is held until the handler has enabled interrupts. */
    h->cpu=(TheronV1ColdCpu){.pc=0x4567,.sp=0xf0,.a=0x12,.x=0x34,.y=0x56,.p=0x80};
    TheronV1ColdCpu original=h->cpu;
    b.irq_active=true; b.irq2_active=true; b.interrupted=h->cpu;
    memcpy(b.mpr,mpr,8);
    TheronV1CpuIrqSample cd_sample={.previous_p=0,.mask_delay=1,.pending=1};
    assert(theron_v1_native_irq2_enter_live(&h->bus,&h->cpu,&clock,
        b.speed,cd_sample,&b.irq,200));
    for (unsigned i=0;h->cpu.pc!=0xe7c2 || b.irq.remaining_master;i++) {
        assert(i<200);
        if (line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        bool instruction=!b.irq.remaining_master;
        uint8_t previous=h->cpu.p;
        int r=theron_v1_native_irq2_step_live(&h->bus,&h->cpu,&clock,b.speed,&b.irq,200);
        assert(r==0);
        if (instruction) b.irq2_previous_p=previous;
    }
    assert(!(b.irq2_previous_p&4u) && !(h->cpu.p&4u));
    TheronV1ColdCpu outer_cpu=h->cpu;
    /* The interrupt is accepted only when outstanding IRQ2 clock debt drains. */
    b.irq.remaining_master=3;
    TheronV1CpuIrqSample sample; bool handled=false;
    display.irq_asserted=true;
    assert(fragment_irq(&b,&sample,&handled,200)==THERON_BOOT_BRIDGE_STEP);
    assert(handled && !b.irq1_over_irq2 && h->cpu.pc==0xe7c2 && !b.irq.remaining_master);
    assert(fragment_irq(&b,&sample,&handled,200)==THERON_BOOT_BRIDGE_STEP);
    assert(handled && b.irq1_over_irq2 && !b.irq2_active && h->cpu.pc==0xe870);
    assert(h->cpu.sp==0xe5 && ram[0x1e6]==(outer_cpu.p&~0x10u) && ram[0x1e7]==0xc2 && ram[0x1e8]==0xe7);
    /* The System Card fast vector selects the game's RAM IRQ handler.
     * Install its source-locked instruction bytes as the test fixture. */
    static const uint8_t ram_code[]={
        0x48,0xda,0x5a,0x43,0x04,0x48,0x18,0xa9,0x02,0x6d,0xf5,0xff,
        0x53,0x04,0x20,0x43,0x49,0xee,0x31,0x3b,0xd0,0x03,0xee,0x32,
        0x3b,0x68,0x53,0x04,0x7a,0xfa,0x68,0x40};
    ram[0xf5]=2; ram[0x202]=0x36; ram[0x203]=0x3b;
    memcpy(ram+0x1b36,ram_code,sizeof ram_code);
    b.ram_irq_source=(TheronV1GameRamIrqSource){.ready=true,.jp=true};
    for (unsigned i=0;b.phase!=BOOT_RAM_IRQ;i++) {
        assert(i<200);
        if (line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        TheronV1BootBridgeResult r=fragment_irq(&b,&sample,&handled,200);
        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
    }
    /* Execute the real RAM handler. The graphics callback's return is a
     * fixture boundary; the original RAM handler restores all registers. */
    for (unsigned i=0;!b.ram_done;i++) {
        assert(i<100);
        unsigned cycles=0;
        TheronV1GameRamIrqResult r=theron_v1_native_game_ram_irq_step(
            &b.ram_irq,&h->bus,&h->cpu,&cycles);
        assert(r!=THERON_GAME_RAM_IRQ_INVALID && cycles);
        uint64_t used=0;
        TheronV1HostAudioClockResult z=theron_v1_host_audio_clock_advance(
            &clock,cycles*3u,200,&used);
        assert(z==THERON_V1_CLOCK_BRIDGE_ADVANCED && used==cycles*3u);
        if (r==THERON_GAME_RAM_IRQ_CALL) {
            assert(h->cpu.pc==0x4943);
            h->cpu.sp=(uint8_t)(h->cpu.sp+2u); h->cpu.pc=0x3b47;
        }
        if (r==THERON_GAME_RAM_IRQ_RETURN) b.ram_done=true;
    }
    /* Completion validates CPU/MPR and reinstates the suspended IRQ2. */
    b.irq_return_phase=BOOT_LOADED;
    h->cpu.a^=1u;
    assert(finish_ram_irq(&b)==THERON_BOOT_BRIDGE_ERROR);
    assert(b.irq1_over_irq2 && !b.irq2_active);
    h->cpu.a^=1u; b.failed=false;
    assert(finish_ram_irq(&b)==THERON_BOOT_BRIDGE_STEP);
    assert(b.irq_active && b.irq2_active && b.irq.entered);
    assert(!memcmp(&outer_cpu,&h->cpu,sizeof outer_cpu));
    assert(!memcmp(&original,&b.interrupted,sizeof original) && !memcmp(b.mpr,mpr,8));
    assert(b.irq2_previous_p==h->cpu.p);
    /* Once the IRQ1 source is acknowledged, the suspended IRQ2 executes
     * the authentic instruction after CLI, with its original owner. */
    io.status=0;
    for (unsigned i=0;h->cpu.pc==0xe7c2;i++) {
        assert(i<10);
        if (line.between_frames) assert(theron_v1_host_audio_clock_next_frame(&clock));
        TheronV1BootBridgeResult r=fragment_irq(&b,&sample,&handled,200);
        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
    }
    assert(h->cpu.pc==0xe7c5 && b.irq2_active);
    puts("PASS: live IRQ1 interrupts and restores IRQ2 context");
    return 0;
}
