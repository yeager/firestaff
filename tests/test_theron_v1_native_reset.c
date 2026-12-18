#include "theron_v1_native_reset.h"
#include "theron_v1_native_reset_splash_tail.h"
#include "theron_v1_native_reset_splash_loop.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static bool saw_vdc_low_three;
static unsigned clear_high_writes;

static bool io_read(void *ctx,uint32_t a,uint8_t *v)
{
    if (a<0x1fe000u || a>0x1fffffu) return false;
    *v=((uint8_t *)ctx)[a-0x1fe000u]; return true;
}
static bool io_write(void *ctx,uint32_t a,uint8_t v)
{
    if (a<0x1fe000u || a>0x1fffffu) return false;
    if (a==0x1fe002u && v==3u) saw_vdc_low_three=true;
    if (a==0x1fe003u && v==2u) clear_high_writes++;
    ((uint8_t *)ctx)[a-0x1fe000u]=v; return true;
}
int main(void)
{
    uint8_t main_ram[8192], backup[2048], mpr[8];
    uint8_t *cd=malloc(262144);
    assert(cd);
    memset(main_ram,0x55,sizeof main_ram);
    memset(backup,0x66,sizeof backup);
    memset(mpr,0x33,sizeof mpr);
    uint8_t control[8192]={0}; control[0x1804]=0x81; control[0x1803]=0x10; control[0x1807]=0x5a;
    TheronV1SceneColdBusStorage storage={main_ram,sizeof main_ram,cd,262144,
        backup,sizeof backup,NULL,0,io_read,io_write,control};
    TheronV1SceneColdMappedBus bus={0};
    assert(theron_v1_scene_cold_bus_bind(&bus,&storage,mpr,false));
    TheronV1ColdCpu cpu={0x1234,0x11,0x22,0x77,0x08,0x44};
    TheronV1NativeReset reset={0};
    assert(theron_v1_native_reset_bind(&reset,&bus,&cpu));
    assert(cpu.pc==0xe0f3 && bus.mpr[7]==0 && bus.mpr[0]==0x33);
    assert(main_ram[0x1ff]==0x55);
    unsigned total=0,steps=0,speed_events=0,irq_windows=0;
    for (;;) {
        if (cpu.pc==0xe2f9) break;
        /* Exercise TRB with both selected and unselected bits set. */
        if (cpu.pc==0xf38c) control[0x1802]=0xf5;
        unsigned cycles=0;
        bool speed=false;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (result==THERON_NATIVE_RESET_IRQ_WINDOW) {
            assert(cpu.pc==0xcb27 && !(cpu.p&4) && !cycles && !speed);
            TheronV1CpuIrqSample pending={.previous_p=cpu.p,.mask_delay=4,.pending=4};
            assert(!theron_v1_native_reset_irq_resume(&reset,pending));
            pending.pending=0;
            assert(theron_v1_native_reset_irq_resume(&reset,pending));
            irq_windows++; continue;
        }
        if (result==THERON_NATIVE_RESET_BOUNDARY) { assert(!cycles && !speed); break; }
        assert(result==THERON_NATIVE_RESET_STEP && cycles && ++steps<5000);
        total+=cycles;
        if (speed) { assert(cpu.pc==0xe0f5 && cycles==3); speed_events++; }
    }
    const uint8_t expected[]={0xff,0xf8,0x80,0x81,0x82,0x83,0x01,0x00};
    assert(!memcmp(bus.mpr,expected,sizeof expected));
    assert(cpu.pc==0xe2f9 && cpu.a==0 && cpu.x==0x1f && cpu.y==0xdd);
    assert(control[0]==0x0b && control[2]==0x1f && control[3]==0x04 && control[0x400]==4);
    assert(control[0x1804]==0x81 && control[0x1802]==0x90 && control[0x180b]==0 && control[0x180d]==0 && control[0x180f]==0);
    assert(main_ram[0x27e]==0x5a && (cpu.p&1));
    assert(cpu.sp==0xf9 && (cpu.p&0x0c)==0 && speed_events==1 && irq_windows==1);
    assert(main_ram[0x1ff]==0xe1 && main_ram[0x1fe]==0x08);

    for (unsigned i=0;i<0x100;i++) if (i!=0xe7 && i!=0xf7) assert(main_ram[i]==0);
    for (unsigned i=0x200;i<0x2000;i++)
        if ((i<0x200 || i>0x20b) && i!=0x27e && i!=0x242 && (i<0x244 || i>0x246) && (i<0x284 || i>0x285)) assert(main_ram[i]==0);
    assert(main_ram[0x242]==0x10 && main_ram[0x244]==0 && main_ram[0x245]==0x20 && main_ram[0x246]==0x1e);
    assert(main_ram[0x284]==0 && main_ram[0x285]==0xe0);
    assert(main_ram[0xe7]==0x80 && main_ram[0xe6]==0 && main_ram[0xf5]==0 && main_ram[0xf7]==0x0b);
    for (unsigned i=0;i<12;i++) assert(main_ram[0x200+i]==(i%2 ? 0xe8 : 0xe2));
    assert(backup[0]==0x66 && total>0);
    for (unsigned n=0;;n++) {
        if (cpu.pc==0xcb97) break;
        unsigned cycles; bool speed;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (result==THERON_NATIVE_RESET_BOUNDARY) break;
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<1000);
    }
    assert(cpu.pc==0xcb97 && cpu.a==0x10 && cpu.y==0 && !(cpu.p&1));
    assert(control[0]==9 && control[2]==0x10 && control[3]==4);
    for (unsigned n=0;cpu.pc!=0xcb9e;n++) {
        unsigned cycles; bool speed;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<100);
    }
    assert(cpu.pc==0xcb9e && cpu.a==0 && cpu.y==0);
    for (unsigned n=0;cpu.pc!=0xcbb1;n++) {
        unsigned cycles; bool speed;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<100);
    }
    assert(cpu.pc==0xcbb1 && cpu.a==0x10 && control[0]==0x0f && control[2]==0);
    assert(main_ram[0x243]==0 && main_ram[0x214]==0 && main_ram[0x215]==0x10);
    assert(main_ram[0x226]==0 && main_ram[0x227]==0);
    for (unsigned n=0;cpu.pc!=0xe4ae;n++) {
        unsigned cycles; bool speed;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<100);
    }
    assert(cpu.pc==0xe4ae && cpu.a==1 && cpu.y==0);
    assert(main_ram[0x100u|((cpu.sp+1u)&255u)]==0xb3);
    assert(main_ram[0x100u|((cpu.sp+2u)&255u)]==0xcb);
    unsigned scans=0,clear_words=0;
    for (unsigned n=0;;n++) {
        unsigned cycles; bool speed;
        if (cpu.pc==0xcbc3) break;
        if (cpu.pc==0xe4ae) scans++;
        if (cpu.pc==0xe5f5) clear_words++;
        if (cpu.pc==0xe4e0 && scans==5) {
            for (unsigned i=0;i<5;i++) assert(main_ram[0x22d+i]==0xef);
        }
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (result==THERON_NATIVE_RESET_BOUNDARY) break;
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<2500);
    }
    assert(cpu.pc==0xcbc3 && cpu.y==5 && scans==10 && clear_words==256);
    for (unsigned i=0;i<5;i++) {
        assert(main_ram[0x228+i]==0xef);
        assert(main_ram[0x22d+i]==0);
        assert(main_ram[0x232+i]==0xef);
    }
    /* Execute the live BSR, VDC clear and RTS, then initialize the
     * source work area through the next vblank service boundary. */
    clear_high_writes=0;
    uint8_t before_sp=cpu.sp;
    for (unsigned n=0;cpu.pc!=0xcbe6;n++) {
        unsigned cycles; bool speed;
        assert(theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_STEP);
        assert(cycles && !speed && n<26000);
    }
    assert(clear_high_writes==4096 && cpu.sp==before_sp);
    assert(main_ram[0x220]==0 && main_ram[0x221]==0xc8);
    assert(main_ram[0x222]==4 && main_ram[0x223]==0 && main_ram[0x224]==0xc8);
    assert(main_ram[0x225]==4 && main_ram[0x21f]==2);
    /* Exercise both the busy and already-initialized VBlank paths. */
    main_ram[0xf5]=0; main_ram[0xf3]=0x80; main_ram[0x241]=0x31;
    for (unsigned n=0;cpu.pc!=0xcbe9;n++) {
        unsigned cycles; bool speed;
        if (cpu.pc==0xe3c1) main_ram[0x241]=0x32;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (result==THERON_NATIVE_RESET_IRQ_WINDOW) {
            assert(cpu.pc==0xe3b9 && reset.irq_pc==cpu.pc);
            TheronV1CpuIrqSample sample={.previous_p=cpu.p,.mask_delay=4,.pending=0};
            assert(theron_v1_native_reset_irq_resume(&reset,sample)); continue;
        }
        if (result==THERON_NATIVE_RESET_BOUNDARY) break;
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<50);
    }
    assert(cpu.pc==0xcbe9 && cpu.sp==before_sp && !(cpu.p&4u));
    /* Direct busy branch skips CLI and returns to a real stack caller. */
    cpu.pc=0xe3b5; cpu.p|=4u; main_ram[0xf5]=2;
    main_ram[0x100u|((cpu.sp+1u)&255u)]=0xe8;
    main_ram[0x100u|((cpu.sp+2u)&255u)]=0xcb;
    for (unsigned n=0;cpu.pc!=0xcbe9;n++) {
        unsigned cycles; bool speed;
        assert(theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_STEP);
        assert(cycles && !speed && n<5);
    }
    assert(cpu.p&4u);
    /* The source dispatch requires the enabled pad, transition and held bits. */
    main_ram[0x227]=0x1f; main_ram[0x22d]=4; main_ram[0x228]=12;
    main_ram[0x284]=0x34; main_ram[0x285]=0x12; cpu.pc=0xe4e0;
    for (unsigned n=0;;n++) {
        unsigned cycles; bool speed;
        TheronV1NativeResetResult r=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (r==THERON_NATIVE_RESET_BOUNDARY) break;
        assert(r==THERON_NATIVE_RESET_STEP && cycles && !speed && n<30);
    }
    assert(cpu.pc==0x1234 && main_ram[0xe7]==0x80);
    reset.poll_dispatched=false;
    /* Execute the live CC9E setup through its first ROM data read. */
    cpu.pc=0xcbe9;
    uint8_t call_sp=cpu.sp;
    for (unsigned n=0;cpu.pc!=0xccbd;n++) {
        unsigned cycles; bool speed;
        assert(theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_STEP);
        assert(cycles && !speed && n<20);
    }
    assert(cpu.sp==(uint8_t)(call_sp-2) && cpu.x==2 && cpu.y==0);
    assert(main_ram[0xf7]==2 && main_ram[0xec]==0 && main_ram[0xed]==0xc0 && main_ram[0xee]==0);
    assert(main_ram[0x100u|((cpu.sp+1u)&255u)]==0xeb);
    assert(main_ram[0x100u|((cpu.sp+2u)&255u)]==0xcb);
    /* Exercise the alternate width range with the same mapped source state. */
    saw_vdc_low_three=false;
    cpu.pc=0xe2fe;
    for (unsigned n=0;;n++) {
        unsigned cycles; bool speed;
        TheronV1NativeResetResult result=theron_v1_native_reset_step(&reset,&cycles,&speed);
        if (cpu.pc==0xe33c) break;
        assert(result==THERON_NATIVE_RESET_STEP && cycles && !speed && n<1000);
    }
    assert(saw_vdc_low_three);
    assert(cpu.pc==0xe33c && cpu.a==0x0a && cpu.x==0x1f);
    assert(control[0]==0x0b && control[2]==0x1f && control[3]==0x0c);
    for (unsigned n=0;cpu.pc!=0xe340;n++) {
        unsigned cycles; bool speed;
        assert(n<100 && theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_STEP);
        assert(cycles && !speed);
    }
    assert(!(cpu.p&1) && control[0]==9 && control[2]==cpu.a);
    /* Retry is a live nested call. The original source reinitializes
     * dimensions and pushes $E298 before entering $E29D. */
    cpu.pc=0xe292; cpu.a=0x55; cpu.x=0; cpu.y=0;
    for (unsigned i=0;i<4;i++) {
        unsigned n; bool high;
        assert(theron_v1_native_reset_step(&reset,&n,&high)==THERON_NATIVE_RESET_STEP);
        assert(n && !high);
    }
    assert(cpu.pc==0xe29d && cpu.a==0 && cpu.x==0x20 && cpu.y==0x1e);
    assert(main_ram[0x100u|((cpu.sp+1u)&255u)]==0x98);
    assert(main_ram[0x100u|((cpu.sp+2u)&255u)]==0xe2);
    /* Absolute VDC/VCE stores steal one CPU cycle. Immediate ST1/ST2
     * use the direct port path and retain their four-cycle timing. */
    TheronV1ColdCpu saved_cpu=cpu;
    static const uint16_t geometry_io[]={
        0xe2cd,0xe2dd,0xe2eb,0xe2ee,0xe2f5,0xe30f,0xe31f,0xe32d,
        0xe330,0xe337,0xe345,0xe358,0xe35f,0xe362,0xe36b,0xe374,0xe37e
    };
    for (unsigned i=0;i<sizeof geometry_io/sizeof geometry_io[0];i++) {
        cpu.pc=geometry_io[i];
        unsigned n=0; bool high=false;
        assert(theron_v1_native_reset_step(&reset,&n,&high)==THERON_NATIVE_RESET_STEP);
        assert(n==6 && !high);
    }
    static const uint16_t direct_ports[]={0xe2d0,0xe312,0xe348,0xe365,0xe377};
    for (unsigned i=0;i<sizeof direct_ports/sizeof direct_ports[0];i++) {
        cpu.pc=direct_ports[i];
        unsigned n=0; bool high=false;
        assert(theron_v1_native_reset_step(&reset,&n,&high)==THERON_NATIVE_RESET_STEP);
        assert(n==4 && !high);
    }
    cpu=saved_cpu;
    cpu.pc=0xdead;
    unsigned cycles; bool speed;
    assert(theron_v1_native_reset_step(&reset,&cycles,&speed)==THERON_NATIVE_RESET_FAULT);
    /* The source tail can execute without the firmware payload. Its
     * destination remains unavailable until a real VDC write replaces it. */
    Theron_V1_VdcDevice *vdc=malloc(sizeof *vdc);
    assert(vdc);
    theron_v1_vdc_device_init(vdc);
    memset(vdc->vram,0xa5,sizeof vdc->vram);
    bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[4]=0x82;
    bus.mpr[5]=0x83; bus.mpr[6]=1;
    vdc->ports.selected=2; vdc->ports.registers[0]=0x2800;
    cpu=(TheronV1ColdCpu){.pc=0xccde,.a=0xc0,.x=2,.y=0,.sp=0xf9,.p=0};
    assert(theron_v1_scene_cold_bus_write(&bus,0x21fa,0xeb));
    assert(theron_v1_scene_cold_bus_write(&bus,0x21fb,0xcb));
    unsigned tail_cycles=0;
    for (unsigned i=0;;i++) {
        unsigned n=0;
        TheronV1ResetSplashTailResult r=theron_v1_native_reset_splash_tail_step(
            &bus,&cpu,vdc,&n);
        assert(r!=THERON_RESET_SPLASH_INVALID && n && i<20);
        tail_cycles+=n;
        if (r==THERON_RESET_SPLASH_RETURN) break;
    }
    assert(cpu.pc==0xcbec && cpu.sp==0xfb && cpu.a==0x82 && cpu.x==2 && !cpu.y);
    assert(bus.mpr[4]==0x82 && bus.mpr[5]==0x83);
    assert(vdc->ports.registers[0]==0x3800 && vdc->unavailable_words==0x1000);
    assert(!theron_v1_vdc_device_range_available(vdc,0x2800,0x1000));
    assert(theron_v1_vdc_device_range_available(vdc,0x2000,0x800));
    for (unsigned i=0;i<sizeof vdc->vram;i++) assert(vdc->vram[i]==0xa5);
    assert(tail_cycles==17u+6u*0x2000u+53u);
    cpu.pc=0xcceb; vdc->ports.selected=0;
    unsigned n=0;
    assert(theron_v1_native_reset_splash_tail_step(&bus,&cpu,vdc,&n)==THERON_RESET_SPLASH_INVALID);
    /* Opaque source bytes are never read from firmware. IRQs may only
     * leave this owner at a fully known CPU boundary. */
    theron_v1_vdc_device_init(vdc);
    memset(vdc->vram,0xa5,sizeof vdc->vram);
    vdc->ports.selected=2; vdc->ports.registers[0]=0x2000;
    bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[6]=1;
    main_ram[0xec]=0; main_ram[0xed]=0xc0; main_ram[0xee]=0;
    cpu=(TheronV1ColdCpu){.pc=0xccbd,.a=0xc0,.x=2,.y=0,.sp=0xf9,.p=0};
    TheronV1ResetSplashOpaque opaque={0};
    TheronV1CpuIrqSample idle={0,0,0}, pending={0,2,2};
    assert(theron_v1_native_reset_splash_loop_step(&bus,&cpu,vdc,&opaque,idle,&n)==THERON_SPLASH_LOOP_STEP);
    assert(n==7 && cpu.pc==0xccbf && opaque.a_unknown && opaque.nz_unknown && opaque.source==0xc000);
    TheronV1ColdCpu saved=cpu;
    assert(theron_v1_native_reset_splash_loop_step(&bus,&cpu,vdc,&opaque,pending,&n)==THERON_SPLASH_LOOP_IRQ_OPAQUE);
    assert(!memcmp(&cpu,&saved,sizeof cpu));
    unsigned loop_steps=0; bool saw_known_irq=false;
    for (;;) {
        if (cpu.pc==0xccd0 && !opaque.a_unknown) {
            saved=cpu;
            assert(theron_v1_native_reset_splash_loop_step(&bus,&cpu,vdc,&opaque,pending,&n)==THERON_SPLASH_LOOP_IRQ);
            assert(!memcmp(&cpu,&saved,sizeof cpu)); saw_known_irq=true;
        }
        TheronV1ResetSplashLoopResult lr=theron_v1_native_reset_splash_loop_step(
            &bus,&cpu,vdc,&opaque,idle,&n);
        if (lr==THERON_SPLASH_LOOP_DONE) break;
        assert(lr==THERON_SPLASH_LOOP_STEP && n && ++loop_steps<100000);
    }
    assert(saw_known_irq && cpu.pc==0xccde && cpu.a==0xc8 && cpu.x==0 && cpu.y==8);
    assert(main_ram[0xec]==0 && main_ram[0xed]==0xc8 && main_ram[0xee]==0);
    assert(vdc->ports.registers[0]==0x3000 && vdc->unavailable_words==0x1000);
    assert(!theron_v1_vdc_device_range_available(vdc,0x2000,0x1000));
    for (unsigned i=0;i<sizeof vdc->vram;i++) assert(vdc->vram[i]==0xa5);
    free(vdc);
    free(cd);
    return 0;
}
