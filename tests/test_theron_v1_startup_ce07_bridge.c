#include "theron_v1_startup_low_us_4b88_bitmap.h"
#include "theron_v1_startup_low_us_4b75.h"
#include "theron_v1_startup_low_us_4ba7_bitmap.h"
#include "theron_v1_startup_low_us_4ba7.h"
#include "theron_v1_startup_low_us_4b64.h"
#include "theron_v1_startup_low_us_4b45_bitmap.h"
#include "theron_v1_scene_jp_bios_glyph.h"
#include "theron_v1_native_scene_main_gate.h"
#include "theron_v1_host_physical_pad.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_startup_ground_frame.h"
#include "theron_v1_startup_low_divide.h"
/* Exercise the private startup dispatcher with the actual selected frame.
 * The bridge owns this state, so include its implementation in this test. */
#include "../src/theron/theron_v1_native_boot_bridge.c"
#include <assert.h>

/* Independent byte-fetch oracle for the original classification helper.
 * Stop at its next source-owned callee or return. */
static uint8_t diff53_read(TheronV1SceneColdMappedBus *b,uint16_t p)
{
    uint8_t v=0;
    assert(theron_v1_scene_cold_bus_read(b,p,&v));
    return v;
}
static void diff53_write(TheronV1SceneColdMappedBus *b,uint16_t p,uint8_t v)
{
    assert(theron_v1_scene_cold_bus_write(b,p,v));
}
static uint8_t diff53_fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    return diff53_read(b,c->pc++);
}
static void diff53_nz(TheronV1ColdCpu *c,uint8_t v)
{
    c->p=(uint8_t)((c->p&0x7du)|(v&0x80u)|(v?0u:2u));
}
static unsigned diff53_oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t op=diff53_fetch(b,c),v,lo,hi,old;
    unsigned sum;
    switch(op) {
    case 0x20:
        lo=diff53_fetch(b,c); hi=diff53_fetch(b,c); --c->pc;
        diff53_write(b,(uint16_t)(0x2100u|c->sp--),(uint8_t)(c->pc>>8));
        diff53_write(b,(uint16_t)(0x2100u|c->sp--),(uint8_t)c->pc);
        c->pc=(uint16_t)(lo|((uint16_t)hi<<8)); return 7;
    case 0x60:
        lo=diff53_read(b,(uint16_t)(0x2100u|++c->sp));
        hi=diff53_read(b,(uint16_t)(0x2100u|++c->sp));
        c->pc=(uint16_t)((lo|((uint16_t)hi<<8))+1u); return 7;
    case 0xa5:
        v=diff53_fetch(b,c); c->a=diff53_read(b,(uint16_t)(0x2000u|v));
        diff53_nz(c,c->a); return 4;
    case 0x29: c->a&=diff53_fetch(b,c); diff53_nz(c,c->a); return 2;
    case 0x4a:
        c->p=(uint8_t)((c->p&~1u)|(c->a&1u)); c->a>>=1;
        diff53_nz(c,c->a); return 2;
    case 0xaa: c->x=c->a; diff53_nz(c,c->x); return 2;
    case 0xe0:
        v=diff53_fetch(b,c); c->p=(uint8_t)((c->p&~1u)|(c->x>=v?1u:0u));
        diff53_nz(c,(uint8_t)(c->x-v)); return 2;
    case 0xd0: {
        int8_t delta=(int8_t)diff53_fetch(b,c);
        if(c->p&2u) return 2;
        c->pc=(uint16_t)(c->pc+delta); return 4;
    }
    case 0xa9: c->a=diff53_fetch(b,c); diff53_nz(c,c->a); return 2;
    case 0x18: c->p&=(uint8_t)~1u; return 2;
    case 0x69:
        v=diff53_fetch(b,c); old=c->a; sum=old+v+(c->p&1u);
        c->a=(uint8_t)sum;
        c->p=(uint8_t)((c->p&~0x41u)|(sum>255u?1u:0u)|
            ((~(old^v)&(old^c->a)&0x80u)?0x40u:0u));
        diff53_nz(c,c->a); return 2;
    default: fprintf(stderr,"unexpected classification opcode %02x at %04x\n",op,c->pc-1); abort();
    }
}
static void diff53_check(TheronV1SceneColdMappedBus *original,TheronV1ColdCpu initial)
{
    assert(initial.pc==0x53efu && !original->validity);
    uint8_t a_ram[8192],r_ram[8192];
    for(unsigned sample=0;sample<256;sample++) {
        memcpy(a_ram,original->storage.main_ram,sizeof a_ram);
        a_ram[0x37]=(uint8_t)sample;
        memcpy(r_ram,a_ram,sizeof r_ram);
        TheronV1SceneColdMappedBus a=*original,r=*original;
        a.storage.main_ram=a_ram; r.storage.main_ram=r_ram;
        TheronV1ColdCpu ac=initial,rc=initial;
        for(unsigned n=0;;n++) {
            if(ac.pc!=0x53efu && !(ac.pc>=0x510cu && ac.pc<=0x5112u) &&
               !(ac.pc>=0x53f2u && ac.pc<=0x5433u)) break;
            assert(n<40);
            unsigned cycles=0;
            assert(theron_v1_native_loaded_entry_step(&a,&ac,&cycles)==THERON_LOADED_ENTRY_STEP);
            unsigned expected=diff53_oracle(&r,&rc);
            assert(cycles==expected && ac.pc==rc.pc && ac.sp==rc.sp &&
                ac.a==rc.a && ac.x==rc.x && ac.y==rc.y && ac.p==rc.p);
            assert(!memcmp(a_ram,r_ram,sizeof a_ram) && !memcmp(a.mpr,r.mpr,8));
        }
    }
}

static bool scan(void *ctx,TheronV1HostScanEvent event,unsigned line,int flags)
{ (void)ctx; (void)event; (void)line; (void)flags; return true; }
static bool test_read_io(void *ctx,uint32_t addr,uint8_t *v)
{ (void)ctx; (void)addr; *v=0; return true; }
static bool test_write_io(void *ctx,uint32_t addr,uint8_t v)
{ (void)ctx; (void)addr; (void)v; return true; }
/* Compare the public bridge's clocked low divide against a byte-fetch
 * interpreter. The code and enclosing frame come from each original track. */
static uint8_t lowdiv_fetch(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{ return diff53_read(b,c->pc++); }
static void lowdiv_cmp(TheronV1ColdCpu *c,uint8_t a,uint8_t v)
{
    c->p=(uint8_t)((c->p&~1u)|(a>=v?1u:0u));
    diff53_nz(c,(uint8_t)(a-v));
}
static unsigned lowdiv_oracle(TheronV1SceneColdMappedBus *b,TheronV1ColdCpu *c)
{
    uint8_t op=lowdiv_fetch(b,c),v,addr,old,carry;
    unsigned sum;
    switch(op) {
    case 0xa5: addr=lowdiv_fetch(b,c); c->a=diff53_read(b,0x2000u|addr);
        diff53_nz(c,c->a); return 4;
    case 0x05: case 0x25:
        addr=lowdiv_fetch(b,c); v=diff53_read(b,0x2000u|addr);
        if(op==0x05) c->a|=v; else c->a&=v;
        diff53_nz(c,c->a); return 4;
    case 0xf0: case 0xd0: case 0x90: case 0x80: {
        int8_t delta=(int8_t)lowdiv_fetch(b,c);
        bool take=op==0x80 || (op==0xf0 ? !!(c->p&2u) :
            op==0xd0 ? !(c->p&2u) : !(c->p&1u));
        if(take) c->pc=(uint16_t)(c->pc+delta);
        return take?4:2;
    }
    case 0x64: addr=lowdiv_fetch(b,c); diff53_write(b,0x2000u|addr,0); return 4;
    case 0xa2: case 0xa6: case 0xa4: {
        addr=lowdiv_fetch(b,c);
        v=op==0xa2 ? addr : diff53_read(b,0x2000u|addr);
        if(op==0xa4) c->y=v; else c->x=v;
        diff53_nz(c,v); return op==0xa2?2:4;
    }
    case 0x86: addr=lowdiv_fetch(b,c); diff53_write(b,0x2000u|addr,c->x); return 4;
    case 0xc4: case 0xe4:
        addr=lowdiv_fetch(b,c); v=diff53_read(b,0x2000u|addr);
        lowdiv_cmp(c,op==0xc4?c->y:c->x,v); return 4;
    case 0xe6: case 0xc6: case 0x06: case 0x26: {
        addr=lowdiv_fetch(b,c); v=diff53_read(b,0x2000u|addr);
        if(op==0xe6) ++v;
        else if(op==0xc6) --v;
        else {
            carry=c->p&1u; c->p=(uint8_t)((c->p&~1u)|(v>>7));
            v=(uint8_t)((v<<1)|(op==0x26?carry:0u));
        }
        diff53_write(b,0x2000u|addr,v); diff53_nz(c,v); return 6;
    }
    case 0x38: c->p|=1u; return 2;
    case 0x8a: c->a=c->x; diff53_nz(c,c->a); return 2;
    case 0x98: c->a=c->y; diff53_nz(c,c->a); return 2;
    case 0xaa: c->x=c->a; diff53_nz(c,c->x); return 2;
    case 0xa8: c->y=c->a; diff53_nz(c,c->y); return 2;
    case 0x2a:
        old=c->a; carry=c->p&1u; c->p=(uint8_t)((c->p&~1u)|(old>>7));
        c->a=(uint8_t)((old<<1)|carry); diff53_nz(c,c->a); return 2;
    case 0xe5:
        addr=lowdiv_fetch(b,c); v=diff53_read(b,0x2000u|addr); old=c->a;
        sum=(c->p&1u)?0u:1u; c->a=(uint8_t)(old-v-sum);
        c->p=(uint8_t)((c->p&~0x41u)|((unsigned)old>=(unsigned)v+sum?1u:0u)|
            (((old^v)&(old^c->a)&0x80u)?0x40u:0u));
        diff53_nz(c,c->a); return 4;
    case 0x60: {
        uint8_t lo=diff53_read(b,(uint16_t)(0x2100u|++c->sp));
        uint8_t hi=diff53_read(b,(uint16_t)(0x2100u|++c->sp));
        c->pc=(uint16_t)((lo|((unsigned)hi<<8))+1u); return 7;
    }
    default: fprintf(stderr,"unexpected divide opcode %02x at %04x\n",op,c->pc-1); abort();
    }
}
static void lowdiv_bridge_test(TheronV1SceneColdHost *host,bool jp)
{
    uint8_t *ram=host->bus.storage.main_ram,original[8192],reference[8192];
    memcpy(original,ram,sizeof original);
    static const uint16_t divisors[]={0,1,2,3,7,0x80,0xff,0x100,0x7fff,0xffff};
    static const uint16_t dividends[]={0,1,0x13,0x100,0x4321,0x7fff};
    TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
    TheronV1HostLineClock line={0};
    TheronV1HostAudioClockBridge clock={.line=&line};
    route->stage.runtime.host=*host;
    TheronV1SceneColdHost *rh=&route->stage.runtime.host;
    rh->bound=true;
    route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
    route->phase=BOOT_LOADED; route->startup_ready=true;
    route->startup_far_source.jp=jp; route->speed=THERON_CPU_CLOCK_HIGH;
    rh->bus.mpr[0]=0xff; rh->bus.mpr[1]=0xf8; rh->bus.mpr[2]=0x68;
    rh->bus.mpr[3]=0x6f; rh->bus.mpr[4]=0x70; rh->bus.mpr[5]=0x70;
    rh->bus.mpr[6]=0x6a; rh->bus.mpr[7]=0;
    static const uint8_t jp_frame[]={0xf0,0xd9,0x78,0xd9,0x77,0x45,0xe8,0xda,
        0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
        0x04,0x42,0x3f,0x40};
    static const uint8_t us_frame[]={0x03,0xda,0x8b,0xd9,0x7d,0x45,0xfb,0xda,
        0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
        0x07,0x42,0x3f,0x40};
    for(unsigned di=0;di<sizeof divisors/sizeof divisors[0];di++)
    for(unsigned ni=0;ni<sizeof dividends/sizeof dividends[0];ni++) {
        memcpy(ram,original,sizeof original);
        memcpy(ram+0x1e7,jp?jp_frame:us_frame,sizeof jp_frame);
        ram[0x11]=(uint8_t)divisors[di]; ram[0x12]=(uint8_t)(divisors[di]>>8);
        ram[0x0f]=(uint8_t)dividends[ni]; ram[0x10]=(uint8_t)(dividends[ni]>>8);
        memcpy(reference,ram,sizeof reference);
        TheronV1SceneColdMappedBus ref=rh->bus; ref.storage.main_ram=reference;
        rh->cpu=(TheronV1ColdCpu){.pc=jp?0x5abd:0x5abf,.sp=0xe6,.p=0x04,
            .a=0x79,.x=0x31,.y=0x92};
        TheronV1ColdCpu rc=rh->cpu;
        /* Reject a corrupt live return, enclosing frame, bank, or opcode. */
        unsigned rejected_cycles=0;
        uint8_t saved=ram[0x1e7];
        ram[0x1e7]^=1u;
        assert(!theron_v1_startup_low_divide_step(&rh->bus,&rh->cpu,&rejected_cycles,jp));
        ram[0x1e7]=saved;
        saved=ram[0x1e9]; ram[0x1e9]^=1u;
        assert(!theron_v1_startup_low_divide_step(&rh->bus,&rh->cpu,&rejected_cycles,jp));
        ram[0x1e9]=saved;
        rh->bus.mpr[2]^=1u;
        assert(!theron_v1_startup_low_divide_step(&rh->bus,&rh->cpu,&rejected_cycles,jp));
        rh->bus.mpr[2]^=1u;
        size_t code_index=(jp?0x5abdu:0x5abfu)&0x1fffu;
        saved=rh->bus.storage.cd_ram[code_index];
        rh->bus.storage.cd_ram[code_index]^=1u;
        assert(!theron_v1_startup_low_divide_step(&rh->bus,&rh->cpu,&rejected_cycles,jp));
        rh->bus.storage.cd_ram[code_index]=saved;

        unsigned n=0;
        while(rh->cpu.pc!=(jp?0xd9f1u:0xda04u) && n++<2000u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            unsigned cycles=lowdiv_oracle(&ref,&rc);
            assert(route->remaining==cycles*3u && rh->cpu.pc==rc.pc &&
                rh->cpu.sp==rc.sp && rh->cpu.a==rc.a && rh->cpu.x==rc.x &&
                rh->cpu.y==rc.y && rh->cpu.p==rc.p);
            assert(!memcmp(ram,reference,sizeof reference));
        }
        assert(n<2000u && rh->cpu.sp==0xe8u);
    }
    memcpy(ram,original,sizeof original);
    free(route);
}

/* Compare public bridge routing with the selected display owner using
 * the actual post-reverse frame and original regional code. */
static void selected_display_bridge_test(TheronV1SceneColdHost *host,
    const uint8_t *raw,size_t len,const char *md5)
{
    uint8_t *ram=host->bus.storage.main_ram, original[8192], reference[8192];
    memcpy(original,ram,sizeof original);
    static const uint8_t frame[]={
        0xe7,0xd1,0x77,0x45,0x5c,0xd1,0x77,0x45,
        0x21,0x46,0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,
        0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,
        0x04,0x42,0x3f,0x40};
    static const uint16_t values[]={0,1,0x0f,0x270f,0x4321,0xffff};
    TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
    assert(vdc); theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    route->stage.runtime.host=*host;
    TheronV1SceneColdHost *rh=&route->stage.runtime.host;
    route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
    route->phase=BOOT_LOADED; route->startup_ready=true;
    assert(theron_v1_startup_far_source_read(raw,len,md5,&route->startup_far_source));
    assert(theron_v1_startup_wait_source_read(raw,len,md5,&route->startup_wait_source));
    route->speed=THERON_CPU_CLOCK_HIGH;
    rh->bus.mpr[0]=0xff; rh->bus.mpr[1]=0xf8; rh->bus.mpr[2]=0x68;
    rh->bus.mpr[3]=0x6f; rh->bus.mpr[4]=0x70; rh->bus.mpr[5]=0x70;
    rh->bus.mpr[6]=0x6c; rh->bus.mpr[7]=0;
    for(unsigned vi=0;vi<sizeof values/sizeof values[0];vi++) {
        memcpy(ram,original,sizeof original);
        memcpy(ram+0x1e2,frame,sizeof frame);
        ram[0x8a]=(uint8_t)values[vi]; ram[0x8b]=(uint8_t)(values[vi]>>8);
        memcpy(reference,ram,sizeof reference);
        TheronV1SceneColdMappedBus ref=rh->bus; ref.storage.main_ram=reference;
        rh->cpu=(TheronV1ColdCpu){.pc=0xd0ea,.sp=0xe1,.p=0,.a=1,.x=0,.y=2};
        TheronV1ColdCpu rc=rh->cpu;
        unsigned n=0;
        while(rh->cpu.pc!=0xd1e8u && n++<20000u) {
            unsigned cycles=0;
            assert(theron_v1_native_selected_display_step(&ref,&rc,&cycles,true));
            route->remaining=0;
            unsigned oldpc=rh->cpu.pc, oldsp=rh->cpu.sp;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"selected bridge pc=%04x sp=%02x result=%d expected next=%04x n=%u\n",oldpc,oldsp,rr,rc.pc,n);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
            assert(route->remaining==cycles*3u && rh->cpu.pc==rc.pc &&
                rh->cpu.sp==rc.sp && rh->cpu.a==rc.a && rh->cpu.x==rc.x &&
                rh->cpu.y==rc.y && rh->cpu.p==rc.p);
            assert(!memcmp(ram,reference,sizeof reference));
        }
        assert(n<20000u && rh->cpu.sp==0xe3u);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0x5e3au && rh->cpu.sp==0xe1u);
    }
    /* The selected BSR frame can also satisfy the older $D13F
     * outer-frame predicate. $D1A2/$D1A4 belong to the selected
     * continuation in that case, not to the $D15B caller. */
    for(unsigned variant=0;variant<2;variant++) {
        rh->bus.mpr[6]=0x6cu;
        memcpy(ram,original,sizeof original);
        rh->bus.mpr[5]=0x70;
        memcpy(ram+0x1e8,frame+6,sizeof frame-6);
        ram[0x1e6]=variant?0x9e:0x84; ram[0x1e7]=0xd1;
        rh->cpu=(TheronV1ColdCpu){.pc=0xd1a2,.sp=0xe5,.p=0,.a=0,.x=0x96,.y=0x7a};
        assert(gr_jp_selected_post_reverse_frame(&rh->bus));
        assert(startup_jp_d13f_frame(&rh->bus));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xd1a4 && rh->cpu.x==0x37 && rh->cpu.sp==0xe5 &&
               route->remaining==6);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xd1a6 && rh->cpu.a==4 && rh->cpu.sp==0xe5 &&
               route->remaining==6);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0x453a && rh->cpu.sp==0xe3 &&
               gr_word(&rh->bus,0x21e4,0xd1a8) && route->remaining==21);
        unsigned steps=0;
        while(rh->cpu.pc!=0xd1aa && steps++<100u) {
            route->remaining=0;
            unsigned pc=rh->cpu.pc, sp=rh->cpu.sp;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"post helper pc=%04x sp=%02x result=%d step=%u\n",pc,sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<100u && rh->cpu.sp==0xe3 && gr_jp_selected_post_body_frame(&rh->bus));
        /* Complete the timed RAM TII, then reach the next display JSR. */
        steps=0;
        while(rh->cpu.pc!=0xd1e8u && steps++<200u) {
            if(rh->cpu.pc==0xd0eau) {
                assert(rh->cpu.sp==0xdfu &&
                       selected_display_frame(&rh->bus,true,rh->cpu.sp,0));
                ram[0x1e2]^=1u;
                assert(!selected_display_frame(&rh->bus,true,rh->cpu.sp,0));
                ram[0x1e2]^=1u;
            }
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "post body pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<200u && rh->cpu.sp==0xe1u &&
               gr_word(&rh->bus,0x21e2,0xd1cdu) &&
               gr_word(&rh->bus,0x21e4,0x4577u) &&
               gr_word(&rh->bus,0x21e6,variant?0xd19eu:0xd184u));
        /* The mapper adds the live bank base in $2000 to $09. */
        ram[0]=0x68;
        /* The second glyph wrapper has two additional live stack bytes. */
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0x5e3au && rh->cpu.sp==0xdfu &&
               gr_word(&rh->bus,0x21e0,0xd1eau) && route->remaining==21);
        steps=0;
        while(rh->cpu.pc!=0xa47du && steps++<100u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live wrapper pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<100u && rh->cpu.sp==0xd9u && rh->bus.mpr[5]==0x71u &&
               gr_word(&rh->bus,0x21da,0x5e51u) &&
               gr_word(&rh->bus,0x2001,0xd1eau));
        ram[0x1e6]^=1u;
        assert(!gr_jp_selected_live_caller(&rh->bus));
        ram[0x1e6]^=1u;
        /* Clock the tile TII and its address loop through the wrapper
         * return, retaining the actual nested BSR frame. */
        steps=0;
        while(rh->cpu.pc!=0x5e52u && steps++<2000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live tile pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<2000u && rh->cpu.sp==0xdbu &&
               gr_word(&rh->bus,0x2001,0xd1eau) &&
               gr_word(&rh->bus,0x21e2,0xd1cdu));
        /* The additional glyph calls the nested address routines before
         * restoring the wrapper's mapper and inline return pointer. */
        steps=0;
        while(rh->cpu.pc!=0xd1ceu && steps++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live posttile pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000u && rh->cpu.sp==0xe3u && rh->bus.mpr[5]==0x70u &&
               gr_word(&rh->bus,0x21e4,0x4577u) &&
               gr_word(&rh->bus,0x21e6,variant?0xd19eu:0xd184u));
        /* The local BSR returns to the first glyph of the next
         * coordinate. Keep its distinct, shorter wrapper frame. */
        steps=0;
        while(rh->cpu.pc!=0x5e52u && steps++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000u && rh->cpu.sp==0xddu &&
               gr_word(&rh->bus,0x21dc,0x5e51u) &&
               gr_word(&rh->bus,0x2001,0xd1d0u));
        steps=0;
        while(rh->cpu.pc!=0xd1e8u && steps++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live next glyph pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000u && rh->cpu.sp==0xe3u && rh->bus.mpr[5]==0x70u &&
               gr_word(&rh->bus,0x21e2,0xd1e7u) &&
               gr_word(&rh->bus,0x21e4,0x4577u));
        steps=0;
        while(rh->cpu.pc!=0x4578u && steps++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live final return pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000u && rh->cpu.sp==0xe5u && rh->bus.mpr[5]==0x70u &&
               gr_word(&rh->bus,0x21e6,variant?0xd19eu:0xd184u));
        /* The composed fixture starts after the outer far call. Seed its
         * saved-context length, which normally comes from the gateway's
         * RAM length table before this fixture begins. */
        ram[0x2ffu]=7u;
        /* Restore the live selected mapper frame and resume the second
         * coordinate setup. The helper uses the authentic saved context. */
        steps=0;
        uint16_t resume=variant?0xd19fu:0xd185u;
        while(rh->cpu.pc!=resume && steps++<200u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live restore pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<200u && rh->cpu.sp==0xe7u && rh->bus.mpr[5]==0x70u &&
               gr_word(&rh->bus,0x21e8,0x4577u));
        steps=0;
        while(rh->cpu.pc!=0x4622u && steps++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) {
            }
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live setup pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000u && rh->cpu.sp==0xebu && rh->bus.mpr[6]==0x6cu);
        steps=0;
        while(rh->cpu.pc!=0xdb31u && steps++<30u) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "live bank restore pc=%04x sp=%02x result=%d step=%u\n",
                rh->cpu.pc,rh->cpu.sp,result,steps);
            assert(result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<30u && rh->cpu.sp==0xeeu && rh->bus.mpr[6]==0x6au &&
               route->startup_phase==START_IDLE);
        assert(route->startup_low_jp_resume && gr_low_jp_return_outer(&rh->bus));
        /* The dispatcher branches on the live $B9/$BA fields. Exercise
         * each source path with the actual restored enclosing frame. */
        static const uint8_t fields[][2]={{0x00,0x00},{0x20,0x00},
            {0x20,0x01},{0x04,0x00}};
        uint8_t saved_ram[8192];
        memcpy(saved_ram,ram,sizeof saved_ram);
        TheronV1ColdCpu saved_cpu=rh->cpu;
        for(unsigned fi=0;fi<sizeof fields/sizeof fields[0];fi++) {
            memcpy(ram,saved_ram,sizeof saved_ram);
            rh->cpu=saved_cpu; rh->bus.mpr[5]=0x70u; rh->bus.mpr[6]=0x6au;
            route->startup_low_jp_resume=true; route->startup_phase=START_IDLE;
            ram[0xb9]=fields[fi][0]; ram[0xba]=fields[fi][1];
            unsigned count=0;
            while(rh->cpu.pc!=0xdb42u && rh->cpu.pc!=0xdb76u &&
                  rh->cpu.pc!=0xdb85u && count++<30u) {
                route->remaining=0;
                TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
                if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                    "live dispatch pc=%04x sp=%02x result=%d field=%u\n",
                    rh->cpu.pc,rh->cpu.sp,result,fi);
                assert(result==THERON_BOOT_BRIDGE_STEP);
            }
            assert(count<30u);
            assert(rh->cpu.pc==(fi==0u?0xdb85u:fi==3u?0xdb76u:0xdb42u));
            if (rh->cpu.pc==0xdb42u) {
                route->remaining=0;
                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(rh->cpu.pc==0xd69cu && rh->cpu.sp==0xebu &&
                    gr_word(&rh->bus,0x21ec,0xdb44u) && !route->startup_low_jp_resume);
            } else {
                count=0;
                while(rh->cpu.pc!=0xdb80u && rh->cpu.pc!=0xdb94u &&
                      rh->cpu.pc!=0xdba3u && rh->cpu.pc!=0xdbaau &&
                      rh->cpu.pc!=0xdbb3u && count++<40u) {
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(route->remaining);
                }
                assert(count<40u && rh->cpu.pc==(fi==3u?0xdb80u:0xdbb3u));
                if(fi==3u) {
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(rh->cpu.pc==0xdb80u && route->startup_phase==START_FAR &&
                        !route->startup_low_jp_resume);
                    count=0;
                    while(rh->cpu.pc!=0x48b0u && count++<100u) {
                        route->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(count<100u && rh->cpu.sp==0xe9u && rh->bus.mpr[6]==0x6au &&
                        gr_word(&rh->bus,0x21eau,0x4621u) &&
                        gr_word(&rh->bus,0x21edu,0xdb84u) && route->startup_phase==START_IDLE);
                    uint8_t original_a=rh->cpu.a;
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(rh->cpu.pc==0x48b2u && ram[0x8a]==original_a && route->remaining==12u);
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(rh->cpu.pc==0x4526u && rh->cpu.sp==0xe7u &&
                        gr_word(&rh->bus,0x21e8u,0x48b4u) && route->startup_phase==START_WAIT);
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(rh->cpu.pc==0x4527u && rh->cpu.sp==0xe6u);
                    /* Finish the real wait by changing the VBlank counter
                     * between its LDA and CMP. */
                    for(unsigned k=0;k<8u && rh->cpu.pc!=0x48b5u;k++) {
                        if(rh->cpu.pc==0x452bu) ram[0x8b7]^=1u;
                        route->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(rh->cpu.pc==0x48b5u && rh->cpu.sp==0xe9u &&
                        route->startup_low_jp_resume);
                    TheronV1ColdCpu after_wait=rh->cpu;
                    uint8_t wait_ram[8192]; memcpy(wait_ram,ram,sizeof wait_ram);
                    for(unsigned y=0;y<2;y++) {
                        rh->cpu=after_wait; memcpy(ram,wait_ram,sizeof wait_ram);
                        rh->bus.mpr[6]=0x6au;
                        rh->bus.mpr[5]=0x70u; ram[0]=0x68u;
                        route->startup_low_jp_resume=true; rh->cpu.y=y?0x80u:0x7fu;
                        rh->cpu.x=y?0x80u:5u;
                        unsigned n=0;
                        while(rh->cpu.pc!=0x4505u && n++<12u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                            assert(route->remaining);
                        }
                        assert(n<12u && rh->cpu.pc==0x4505u && rh->cpu.sp==0xe6u &&
                            ram[7]==(y?1u:7u) && gr_word(&rh->bus,0x21e7u,0x48c4u) &&
                            route->startup_low_jp_resume);
                        uint8_t old_x=rh->cpu.x, old_p=rh->cpu.p;
                        uint8_t bank=(uint8_t)(ram[0]+1u);
                        unsigned cyc=0;
                        ram[0x1e7]^=1u;
                        assert(!gr_low_jp_4505_step(&rh->bus,&rh->cpu,&cyc));
                        ram[0x1e7]^=1u;
                        unsigned k=0;
                        while(rh->cpu.pc!=0x48c5u && k++<12u) {
                            route->remaining=0;
                            unsigned pc=rh->cpu.pc, sp=rh->cpu.sp, m6=rh->bus.mpr[6];
                            int r=theron_v1_native_boot_bridge_step(route,1000);
                            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"FAIL pc=%04x sp=%02x m6=%02x r=%d\n",pc,sp,m6,r);
                            assert(r==THERON_BOOT_BRIDGE_STEP);
                            assert(route->remaining);
                        }
                        assert(k<12u && rh->cpu.sp==0xe8u && rh->cpu.x==old_x &&
                            rh->cpu.p==old_p && rh->bus.mpr[6]==bank &&
                            route->startup_low_jp_resume);
                        uint8_t v[6]; unsigned yy=y?0u:0x7fu;
                        assert(lus_r(&rh->bus,(uint16_t)(0x4913u+yy),&v[0]));
                        assert(lus_r(&rh->bus,(uint16_t)(0x4917u+yy),&v[1]));
                        assert(lus_r(&rh->bus,(uint16_t)(0x491bu+ram[0x8a]),&v[2]));
                        assert(lus_r(&rh->bus,(uint16_t)(0x491fu+ram[0x8a]),&v[3]));
                        assert(lus_r(&rh->bus,(uint16_t)(0x4923u+ram[0x8a]),&v[4]));
                        assert(lus_r(&rh->bus,(uint16_t)(0x4f3cu+old_x),&v[5]));
                        if(y) v[5]=0;
                        uint8_t opcode=0;
                        assert(lus_r(&rh->bus,0x48c5u,&opcode));
                        assert(lus_w(&rh->bus,0x48c5u,(uint8_t)(opcode^1u)));
                        assert(!gr_low_jp_48c5_step(&rh->bus,&rh->cpu,&cyc));
                        assert(lus_w(&rh->bus,0x48c5u,opcode));
                        k=0;
                        while(rh->cpu.pc!=0x48a8u && k++<40u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                            assert(route->remaining);
                        }
                        assert(k<40u && rh->cpu.sp==0xe6u && route->startup_low_jp_resume &&
                            gr_word(&rh->bus,0x21e7u,0x48feu));
                        const uint16_t dst[]={0x4900u,0x4901u,0x490bu,0x490cu,0x490du,0x48ffu};
                        for(unsigned i=0;i<6u;i++) {
                            uint8_t got=0; assert(lus_r(&rh->bus,dst[i],&got) && got==v[i]);
                        }
                        uint8_t mirror=0;
                        assert(lus_r(&rh->bus,0x490fu,&mirror) && mirror==v[0]);
                        assert(lus_r(&rh->bus,0x4910u,&mirror) && mirror==v[1]);
                        route->startup_low_jp_resume=true;
                        assert(rh->cpu.pc==0x48a8u && rh->cpu.sp==0xe6u);
                        uint8_t saved_p=(uint8_t)(rh->cpu.p&~0x92u);
                        k=0;
                        while(rh->cpu.pc!=0xb920u && k++<20u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                            assert(route->remaining);
                        }
                        assert(k<20u && rh->cpu.sp==0xe6u && rh->bus.mpr[5]==0x70u &&
                            rh->cpu.a==8u && rh->cpu.p==saved_p &&
                            gr_word(&rh->bus,0x21e7u,0x48feu) && !route->startup_low_jp_resume);
                        /* The real low-bank caller reaches the shared bitmap
                         * initializer with its own inline return frame. */
                        assert(lus_w(&rh->bus,0x4900u,1u) &&
                               lus_w(&rh->bus,0x4901u,1u));
                        ram[0x1ed]^=1u;
                        assert(!theron_v1_startup_b920_owns(&rh->bus,&rh->cpu));
                        ram[0x1ed]^=1u;
                        k=0;
                        while(rh->cpu.pc!=0xb8c3u && k++<100u) {
                            route->remaining=0;
                            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
                            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                "low48 bitmap pc=%04x sp=%02x result=%d step=%u\n",
                                rh->cpu.pc,rh->cpu.sp,r,k);
                            assert(r==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(k<100u && rh->cpu.sp==0xe4u &&
                            gr_word(&rh->bus,0x21e5u,0xb945u) &&
                            gr_word(&rh->bus,0x2001u,0x48feu) &&
                            gr_word(&rh->bus,0x2003u,0xb92au));
                        TheronV1ColdCpu bitmap=rh->cpu;
                        uint8_t bitmap_ram[8192]; memcpy(bitmap_ram,ram,sizeof bitmap_ram);
                        assert(theron_v1_startup_b8c3_rect_owns(&rh->bus,&rh->cpu));
                        k=0;
                        while(rh->cpu.pc!=0xb946u && k++<40u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(k<40u && rh->cpu.sp==0xe6u);
                        k=0;
                        while(rh->cpu.pc!=0xb952u && k++<2000u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(k<2000u && rh->cpu.sp==0xe6u);
                        route->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        assert(rh->cpu.pc==0xb959u && rh->cpu.sp==0xe6u);
                        route->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        assert(rh->cpu.pc==0xb9a1u && rh->cpu.sp==0xe4u);
                        assert(theron_v1_selected_pixel_read(raw,len,md5,&route->startup_pixel_source));
                        assert(theron_v1_selected_bitmap_read(raw,len,md5,&route->startup_bitmap_source));
                        assert(theron_v1_selected_rect_address_read(raw,len,md5,&route->startup_rect_source));
                        TheronV1ColdCpu pixel=rh->cpu;
                        uint8_t pixel_ram[8192]; memcpy(pixel_ram,ram,sizeof pixel_ram);
                        assert(theron_v1_startup_low_jp_48_bitmap_frame(&rh->bus));
                        ram[0x1ed]^=1u;
                        assert(!theron_v1_startup_low_jp_48_bitmap_frame(&rh->bus));
                        ram[0x1ed]^=1u;
                        unsigned pk=0;
                        while(rh->cpu.pc!=0x4904u && pk++<10000u) {
                            route->remaining=0;
                            int rr=theron_v1_native_boot_bridge_step(route,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                "pixel low48 pc=%04x sp=%02x result=%d\n",rh->cpu.pc,rh->cpu.sp,rr);
                            assert(rr==THERON_BOOT_BRIDGE_STEP);
                        }
                        if(pk>=10000u || rh->cpu.sp!=0xe8u) fprintf(stderr,"low48 final pk=%u pc=%04x sp=%02x a=%02x\n",pk,rh->cpu.pc,rh->cpu.sp,rh->cpu.a);
                        assert(pk<10000u && rh->cpu.sp==0xe8u);
                        TheronV1ColdCpu draw=rh->cpu;
                        uint8_t draw_ram[8192]; memcpy(draw_ram,ram,sizeof draw_ram);
                        for(unsigned sign=0;sign<2u;sign++) {
                            rh->cpu=draw; memcpy(ram,draw_ram,sizeof draw_ram);
                            ram[0x1e9]=sign?0x80u:0x05u;
                            ram[0x1ea]^=1u;
                            unsigned cycles=0;
                            assert(!gr_low_jp_4904_step(&rh->bus,&rh->cpu,&cycles));
                            ram[0x1ea]^=1u;
                            unsigned steps=0;
                            while(rh->cpu.pc!=0xc1dfu && rh->cpu.pc!=0x4622u && steps++<8u) {
                                route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                                assert(route->remaining);
                            }
                            assert(steps<8u && rh->cpu.pc==(sign?0x4622u:0xc1dfu));
                            if(sign) {
                                assert(rh->cpu.sp==0xebu && route->startup_phase==START_RESTORE);
                                route->startup_phase=START_IDLE;
                            } else {
                                assert(rh->cpu.sp==0xe6u && gr_word(&rh->bus,0x21e7u,0x490au));
                                /* The source helper consumes both real JSR frames
                                 * and leaves the saved X and far frame intact. */
                                unsigned k=0;
                                ram[0x1e7]^=1u;
                                unsigned cycles=0;
                                assert(!gr_low_jp_wait_step(&rh->bus,&rh->cpu,&cycles));
                                ram[0x1e7]^=1u;
                                while(rh->cpu.pc!=0xc39eu && k++<40u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(k<40u && rh->cpu.sp==0xe4u &&
                                    gr_word(&rh->bus,0x21e5u,0xc1e4u) &&
                                    gr_word(&rh->bus,0x2001u,0x490au) &&
                                    gr_word(&rh->bus,0x2003u,0xc1e2u) &&
                                    gr_word(&rh->bus,0x21eau,0x4621u));
                                /* The source TAI completes before JSR $C200;
                                 * neither operation may consume the far frame. */
                                assert(gr_low_jp_clip_frame(&rh->bus,&rh->cpu));
                                ram[0x1e5]^=1u;
                                assert(!gr_low_jp_clip_frame(&rh->bus,&rh->cpu));
                                ram[0x1e5]^=1u;
                                k=0;
                                while(rh->cpu.pc!=0xc3a5u && k++<1000u) {
                                    route->remaining=0;
                                    int r=theron_v1_native_boot_bridge_step(route,1000);
                                    assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
                                }
                                assert(k<1000u && !route->tia.active && rh->cpu.sp==0xe4u);
                                route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_STEP && route->remaining==21u);
                                assert(rh->cpu.pc==0xc200u && rh->cpu.sp==0xe2u &&
                                    gr_word(&rh->bus,0x21e3u,0xc3a7u) &&
                                    gr_word(&rh->bus,0x21e5u,0xc1e4u) &&
                                    gr_word(&rh->bus,0x21eau,0x4621u));
                                assert(theron_v1_native_scene_clip_entry_read(raw,len,md5,
                                    &route->game.scene_clip));
                                assert(theron_v1_native_scene_clip_mapper_read(raw,len,md5,
                                    &route->game.scene_clip_mapper));
                                assert(gr_low_jp_descriptor_frame(&rh->bus,&rh->cpu));
                                ram[0x1e3]^=1u;
                                assert(!gr_low_jp_descriptor_frame(&rh->bus,&rh->cpu));
                                ram[0x1e3]^=1u;
                                k=0;
                                while(rh->cpu.pc!=0xc247u && k++<200u) {
                                    route->remaining=0;
                                    int r=theron_v1_native_boot_bridge_step(route,1000);
                                    if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                        "low JP descriptor pc=%04x sp=%02x result=%d\n",
                                        rh->cpu.pc,rh->cpu.sp,r);
                                    assert(r==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(k<200u && rh->cpu.sp==0xe2u &&
                                    gr_word(&rh->bus,0x21e3u,0xc3a7u) &&
                                    gr_word(&rh->bus,0x21e5u,0xc1e4u));
                                assert(theron_v1_native_scene_clip_descriptor_read(raw,len,md5,
                                    &route->game.scene_clip_descriptor));
                                assert(theron_v1_native_scene_clip_bounds_read(raw,len,md5,
                                    &route->game.scene_clip_bounds));
                                assert(theron_v1_native_scene_clip_finish_read(raw,len,md5,
                                    &route->game.scene_clip_finish));
                                k=0;
                                while(rh->cpu.pc!=0xc1e5u && k++<3000u) {
                                    if(route->startup_sprite_clip_phase==23u) {
                                        assert(gr_low_jp_bounds_frame(&rh->bus,&rh->cpu));
                                        ram[0x1e5]^=1u;
                                        assert(!gr_low_jp_bounds_frame(&rh->bus,&rh->cpu));
                                        ram[0x1e5]^=1u;
                                    }
                                    route->remaining=0;
                                    int rr=theron_v1_native_boot_bridge_step(route,1000);
                                    if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                        "low JP bounds pc=%04x sp=%02x phase=%u result=%d\n",
                                        rh->cpu.pc,rh->cpu.sp,route->startup_sprite_clip_phase,rr);
                                    assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(k<3000u && rh->cpu.sp==0xe6u &&
                                    route->startup_sprite_clip_phase==25u);
                                assert(theron_v1_native_scene_far_call_read(raw,len,md5,
                                    &route->game.scene_far));
                                TheronV1ColdCpu caller=rh->cpu;
                                uint8_t caller_ram[8192]; memcpy(caller_ram,ram,sizeof caller_ram);
                                for(unsigned reject=0;reject<2u;reject++) {
                                    rh->cpu=caller; memcpy(ram,caller_ram,sizeof caller_ram);
                                    route->startup_sprite_clip_phase=25u;
                                    if(reject) rh->cpu.p|=2u; else rh->cpu.p&=(uint8_t)~2u;
                                    assert(gr_low_jp_caller_frame(&rh->bus,&rh->cpu,
                                        route->game.scene_far.clear_pc,route->game.scene_far.resume_pc));
                                    ram[0x1ed]^=1u;
                                    assert(!gr_low_jp_caller_frame(&rh->bus,&rh->cpu,
                                        route->game.scene_far.clear_pc,route->game.scene_far.resume_pc));
                                    ram[0x1ed]^=1u;
                                    unsigned n=0;
                                    while(route->startup_sprite_clip_phase==25u && n++<150u) {
                                        route->remaining=0;
                                        int r=theron_v1_native_boot_bridge_step(route,1000);
                                        if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                                            fprintf(stderr,"low JP caller pc=%04x sp=%02x result=%d\n",
                                                rh->cpu.pc,rh->cpu.sp,r);
                                        assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
                                    }
                                    assert(n<150u && (reject ? rh->cpu.sp==0xe8u :
                                        (rh->cpu.pc==0xc515u && rh->cpu.sp==0xe3u)));
                                    if(!reject) {
                                        assert(theron_v1_native_scene_bitmap_setup_read(raw,len,md5,
                                            &route->game.scene_bitmap_setup));
                                        assert(gr_low_jp_draw_frame(&rh->bus,&rh->cpu));
                                        ram[0x1e6]^=1u;
                                        assert(!gr_low_jp_draw_frame(&rh->bus,&rh->cpu));
                                        ram[0x1e6]^=1u;
                                        ram[0x24]=8u; ram[0x25]=1u;
                                        unsigned skips=0, records=0;
                                        n=0;
                                        while(route->startup_sprite_clip_phase==26u && n++<3000u) {
                                            if(rh->cpu.pc==0xc597u) {
                                                ++skips;
                                                assert((rh->cpu.sp==0xdeu &&
                                                    gr_word(&rh->bus,0x21dfu,0xc4b9u)) ||
                                                    (rh->cpu.sp==0xdfu &&
                                                    gr_word(&rh->bus,0x21e0u,0xc4d2u)));
                                                assert(gr_word(&rh->bus,0x21e2u,0xc517u) &&
                                                    gr_word(&rh->bus,0x21e4u,0xc1f3u));
                                                ram[0x100u+rh->cpu.sp+1u]^=1u;
                                                assert(!gr_low_jp_draw_frame(&rh->bus,&rh->cpu));
                                                ram[0x100u+rh->cpu.sp+1u]^=1u;
                                            }
                                            if(rh->cpu.pc==0xc567u) {
                                                ++records;
                                                assert((rh->cpu.sp==0xdcu &&
                                                    gr_word(&rh->bus,0x21ddu,0xc59eu)) ||
                                                    (rh->cpu.sp==0xddu &&
                                                    gr_word(&rh->bus,0x21deu,0xc59eu)));
                                                ram[0x100u+rh->cpu.sp+1u]^=1u;
                                                assert(!gr_low_jp_draw_frame(&rh->bus,&rh->cpu));
                                                ram[0x100u+rh->cpu.sp+1u]^=1u;
                                            }
                                            route->remaining=0;
                                            int rr=theron_v1_native_boot_bridge_step(route,1000);
                                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                "low JP setup pc=%04x sp=%02x result=%d\n",
                                                rh->cpu.pc,rh->cpu.sp,rr);
                                            assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(n<3000u && skips>0u && records>0u &&
                                            rh->cpu.pc==0xc522u && rh->cpu.sp==0xe1u &&
                                            route->startup_sprite_clip_phase==27u);
                                        assert(theron_v1_native_scene_tile_entry_read(raw,len,md5,
                                            &route->game.scene_tile_entry));
                                        TheronV1ColdCpu tile=rh->cpu;
                                        uint8_t tile_ram[8192], tile_mpr[8];
                                        memcpy(tile_ram,ram,sizeof tile_ram);
                                        memcpy(tile_mpr,rh->bus.mpr,sizeof tile_mpr);
                                        const uint8_t values[]={0u,1u,0x21u};
                                        for(unsigned branch=0;branch<3u;branch++) {
                                            rh->cpu=tile; memcpy(ram,tile_ram,sizeof tile_ram);
                                            memcpy(rh->bus.mpr,tile_mpr,sizeof tile_mpr);
                                            route->startup_sprite_clip_phase=27u;
                                            ram[0xa0]=0x80u; ram[0xa1]=0x20u;
                                            ram[0x20]=0u; ram[0x80]=values[branch];
                                            assert(gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                            ram[0x1e4]^=1u;
                                            assert(!gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                            ram[0x1e4]^=1u;
                                            unsigned mapped=0; n=0;
                                            while(route->startup_sprite_clip_phase==27u && n++<200u) {
                                                if(rh->cpu.pc==0x44e7u) {
                                                    ++mapped;
                                                    ram[0x1db]^=1u;
                                                    assert(!gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                                    ram[0x1db]^=1u;
                                                }
                                                route->remaining=0;
                                                int rr=theron_v1_native_boot_bridge_step(route,1000);
                                                if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                    "low JP tile pc=%04x sp=%02x result=%d\n",
                                                    rh->cpu.pc,rh->cpu.sp,rr);
                                                assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(n<200u &&
                                                rh->cpu.pc==(branch==0u?0xc612u:0xc64du) &&
                                                rh->cpu.sp==(branch==2u?0xdcu:0xdfu) &&
                                                mapped==(branch==2u?1u:0u));
                                            assert(route->startup_sprite_clip_phase==
                                                (branch==0u?31u:28u));
                                            {
                                                assert(theron_v1_native_scene_tile_planes_read(raw,len,md5,
                                                    &route->game.scene_tile_planes));
                                                assert(theron_v1_native_scene_tile_address_read(raw,len,md5,
                                                    &route->game.scene_tile_address));
                                                assert(theron_v1_native_scene_vdc_kernel_read(raw,len,md5,
                                                    &route->game.scene_vdc_kernel));
                                                assert(theron_v1_native_scene_tile_cursor_read(raw,len,md5,
                                                    &route->game.scene_tile_cursor));
                                                unsigned seen=0; n=0;
                                                while(route->startup_sprite_clip_phase>=28u && route->startup_sprite_clip_phase<=31u && n++<100000u) {
                                                    if (rh->cpu.pc==0xc70du) ++seen;
                                                    if (n==1u) {
                                                        ram[0x1e0]^=1u;
                                                        assert(!gr_low_jp_render_frame(&rh->bus,&rh->cpu));
                                                        ram[0x1e0]^=1u;
                                                    }
                                                    route->remaining=0;
                                                    int rr=theron_v1_native_boot_bridge_step(route,1000);
                                                    if (rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                        "low JP render pc=%04x sp=%02x phase=%u result=%d\n",
                                                        rh->cpu.pc,rh->cpu.sp,route->startup_sprite_clip_phase,rr);
                                                    assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                }
                                                assert(n<100000u && rh->cpu.pc==0xc525u &&
                                                    rh->cpu.sp==0xe1u && seen==(branch==0u?0u:1u));
                                                assert(route->startup_sprite_clip_phase==32u);
                                                assert(theron_v1_native_scene_row_call_read(raw,len,md5,
                                                    &route->game.scene_row_call));
                                                /* The real DEC/BNE either re-enters $C522 or
                                                 * falls through to the inline callback. */
                                                TheronV1ColdCpu row=rh->cpu;
                                                uint8_t row_ram[8192],row_mpr[8];
                                                memcpy(row_ram,ram,sizeof row_ram);
                                                memcpy(row_mpr,rh->bus.mpr,sizeof row_mpr);
                                                for(unsigned count=1;count<=2u;count++) {
                                                    rh->cpu=row; memcpy(ram,row_ram,sizeof row_ram);
                                                    memcpy(rh->bus.mpr,row_mpr,sizeof row_mpr);
                                                    route->startup_sprite_clip_phase=32u;
                                                    ram[0xc4]=(uint8_t)count;
                                                    assert(gr_low_jp_row_frame(&rh->bus,&rh->cpu));
                                                    ram[0x1e4]^=1u;
                                                    assert(!gr_low_jp_row_frame(&rh->bus,&rh->cpu));
                                                    ram[0x1e4]^=1u;
                                                    unsigned steps=0;
                                                    do {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    } while(route->startup_sprite_clip_phase==32u &&
                                                        steps++<20000u);
                                                    assert(steps<20000u);
                                                    if(count==2u) {
                                                        assert(route->startup_sprite_clip_phase==27u &&
                                                            rh->cpu.pc==0xc522u && rh->cpu.sp==0xe1u);
                                                        /* The cursor has advanced since $C51C
                                                         * saved the original pointer. */
                                                        uint8_t mpr5=rh->bus.mpr[5];
                                                        rh->bus.mpr[5]=0x69u;
                                                        assert(gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                                        ram[0x21]=(uint8_t)(ram[0x1e2]^1u);
                                                        assert(gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                                        ram[0x1e4]^=1u;
                                                        assert(!gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                                        ram[0x1e4]^=1u;
                                                        rh->bus.mpr[5]=0x68u;
                                                        assert(!gr_low_jp_tile_frame(&rh->bus,&rh->cpu));
                                                        rh->bus.mpr[5]=0x69u;
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                        assert(rh->cpu.pc==0xc618u && rh->cpu.sp==0xdfu);
                                                        rh->bus.mpr[5]=mpr5;
                                                    } else
                                                        assert(route->startup_sprite_clip_phase==33u ||
                                                            route->startup_sprite_clip_phase==34u);
                                                }
                                                rh->cpu=row; memcpy(ram,row_ram,sizeof row_ram);
                                                memcpy(rh->bus.mpr,row_mpr,sizeof row_mpr);
                                                route->startup_sprite_clip_phase=32u;
                                                assert(theron_v1_native_scene_row_resume_read(raw,len,md5,
                                                    &route->game.scene_row_resume));
                                                assert(theron_v1_native_scene_bitmap_setup_read(raw,len,md5,
                                                    &route->game.scene_bitmap_setup));
                                                for(unsigned trial=1;trial<=3u;trial++) {
                                                    unsigned rows=trial==1u?1u:2u;
                                                    rh->cpu=row; memcpy(ram,row_ram,sizeof row_ram);
                                                    memcpy(rh->bus.mpr,row_mpr,sizeof row_mpr);
                                                    rh->cpu.pc=0xc52eu;
                                                    route->startup_sprite_clip_phase=33u;
                                                    ram[0x8e]=(uint8_t)rows; ram[0x97]=trial==3u?1u:0u;
                                                    ram[0xa0]=0x80; ram[0xa1]=0x20; ram[0x80]=0;
                                                    ram[0x94]=ram[0x95]=0;
                                                    assert(gr_low_jp_row_resume_frame(&rh->bus,&rh->cpu,33u));
                                                    ram[0x1e4]^=1u;
                                                    assert(!gr_low_jp_row_resume_frame(&rh->bus,&rh->cpu,33u));
                                                    ram[0x1e4]^=1u;
                                                    unsigned steps=0; bool skip=false, nested=false;
                                                    while(route->startup_sprite_clip_phase!=27u &&
                                                          route->startup_sprite_clip_phase!=25u &&
                                                          steps++<20000u) {
                                                        if(route->startup_sprite_clip_phase==35u) skip=true;
                                                        if(rh->cpu.pc==0xc567u) nested=true;
                                                        route->remaining=0;
                                                        int rr=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                            "low JP resume pc=%04x sp=%02x phase=%u result=%d\n",
                                                            rh->cpu.pc,rh->cpu.sp,route->startup_sprite_clip_phase,rr);
                                                        assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(steps<20000u && skip && nested==(trial==3u));
                                                    if(rows==1u) assert(route->startup_sprite_clip_phase==25u &&
                                                        rh->cpu.pc==0xc1f4u && rh->cpu.sp==0xe5u);
                                                    if(rows==1u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP &&
                                                            rh->cpu.pc==0xc1f5u && rh->cpu.sp==0xe6u);
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP &&
                                                            rh->cpu.pc==0xc1f7u && rh->bus.mpr[5]==0x70u);
                                                        /* The real far resume adds the clip's
                                                         * consumed descriptor length to $490A. */
                                                        uint8_t offset=0,lo=0,hi=0;
                                                        assert(lus_r(&rh->bus,0x272bu,&offset) &&
                                                            lus_r(&rh->bus,0x21e7u,&lo) &&
                                                            lus_r(&rh->bus,0x21e8u,&hi));
                                                        uint16_t target=(uint16_t)(0x490au+offset);
                                                        unsigned resume_steps=0;
                                                        while(route->startup_sprite_clip_phase==25u &&
                                                              resume_steps++<100u) {
                                                            if(rh->cpu.pc==0x59a3u) {
                                                                assert(rh->cpu.sp==0xe6u);
                                                                ram[1]^=1u;
                                                                unsigned cycles=0;
                                                                assert(!gr_low_jp_caller_frame(&rh->bus,
                                                                    &rh->cpu,route->game.scene_far.clear_pc,
                                                                    route->game.scene_far.resume_pc));
                                                                ram[1]^=1u;
                                                            }
                                                            route->remaining=0;
                                                            int rr=theron_v1_native_boot_bridge_step(route,1000);
                                                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                                "low JP far resume pc=%04x sp=%02x result=%d\n",
                                                                rh->cpu.pc,rh->cpu.sp,rr);
                                                            assert(rr==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                        }
                                                        assert(resume_steps<100u && rh->cpu.pc==target &&
                                                            rh->cpu.sp==0xe8u && ram[1]==lo && ram[2]==hi);
                                                        /* The consumed descriptor ends at the
                                                         * caller's PLX/RTS, not the $4904 stub. */
                                                        assert(target==0x4911u);
                                                        uint8_t saved_x=ram[0x1e9];
                                                        ram[3]^=1u;
                                                        unsigned cycles=0;
                                                        assert(!gr_low_jp_4904_step(&rh->bus,
                                                            &rh->cpu,&cycles));
                                                        ram[3]^=1u;
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP &&
                                                            rh->cpu.pc==0x4912u && rh->cpu.sp==0xe9u &&
                                                            rh->cpu.x==saved_x);
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP &&
                                                            rh->cpu.pc==0x4622u && rh->cpu.sp==0xebu &&
                                                            route->startup_phase==START_RESTORE &&
                                                            route->startup_saved_mpr6==0x6au);
                                                        /* The real adjusted return is $DB84,
                                                         * not the synthetic $4577 frame. */
                                                        ram[0x1ef]^=1u;
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_BOUNDARY);
                                                        route->boundary=false;
                                                        ram[0x1ef]^=1u;
                                                        unsigned n=0;
                                                        while(rh->cpu.pc!=0xdb85u && n++<10u) {
                                                            route->remaining=0;
                                                            int rr=theron_v1_native_boot_bridge_step(route,1000);
                                                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                                                "4911 restore fail pc=%04x sp=%02x result=%d\n",
                                                                rh->cpu.pc,rh->cpu.sp,rr);
                                                            assert(rr==THERON_BOOT_BRIDGE_STEP);
                                                        }
                                                        assert(n==5u && rh->cpu.pc==0xdb85u &&
                                                            rh->cpu.sp==0xeeu && rh->bus.mpr[6]==0x6au &&
                                                            route->startup_phase==START_IDLE &&
                                                            route->startup_low_jp_resume);
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP);
                                                        /* Subsequent trials restore the CPU/RAM
                                                         * snapshot taken before this handoff. */
                                                        route->startup_phase=START_RESTORE;
                                                        route->startup_low_jp_resume=false;
                                                        route->boundary=false;

                                                    }
                                                    else assert(route->startup_sprite_clip_phase==27u &&
                                                        rh->cpu.pc==0xc522u && rh->cpu.sp==0xe1u);
                                                }
                                                rh->cpu=row; memcpy(ram,row_ram,sizeof row_ram);
                                                memcpy(rh->bus.mpr,row_mpr,sizeof row_mpr);
                                                route->startup_sprite_clip_phase=32u;

                                            }
                                        }
                                        rh->cpu=tile; memcpy(ram,tile_ram,sizeof tile_ram);
                                        memcpy(rh->bus.mpr,tile_mpr,sizeof tile_mpr);

                                    }

                                }



                            }
                        }

                        rh->cpu=pixel; memcpy(ram,pixel_ram,sizeof pixel_ram);

                        /* The empty descriptor branch restores the saved
                         * zero-page pointer through the timed $B985 transfer. */
                        rh->cpu=bitmap; memcpy(ram,bitmap_ram,sizeof bitmap_ram);
                        rh->cpu.pc=0xb937u; rh->cpu.sp=0xe6u; rh->cpu.p|=2u;
                        route->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        assert(rh->cpu.pc==0xb985u);
                        ram[0x1ed]^=1u;
                        assert(!theron_v1_startup_b985_owns(&rh->bus,&rh->cpu));
                        ram[0x1ed]^=1u;
                        k=0;
                        while(rh->cpu.pc!=0x59a3u && k++<10u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(k<10u && rh->cpu.sp==0xe6u && rh->cpu.a==6u);
                    }
                    route->startup_phase=START_IDLE;
                    route->startup_wait_next=route->startup_wait_return=0;
                }
            }
            if (fi==0u) {
                TheronV1ColdCpu entry=rh->cpu;
                uint8_t before[8192]; memcpy(before,ram,sizeof before);
                for(unsigned bit=0;bit<2;bit++) {
                    rh->cpu=entry; memcpy(ram,before,sizeof before);
                    route->startup_low_jp_resume=true;
                    ram[0xb9]=bit?0x80u:0u; ram[0xbb]=3u;
                    ram[0x1ef]^=1u;
                    unsigned cycles=0;
                    assert(!gr_low_jp_upper_step(&rh->bus,&rh->cpu,&cycles));
                    ram[0x1ef]^=1u;
                    unsigned n=0;
                    while(rh->cpu.pc!=0xdbcfu && rh->cpu.pc!=0xd69cu && n++<10u) {
                        route->remaining=0;
                        { unsigned pc=rh->cpu.pc; int r=theron_v1_native_boot_bridge_step(route,1000); if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"FAIL pc=%04x sp=%02x\n",pc,rh->cpu.sp); assert(r==THERON_BOOT_BRIDGE_STEP); }
                        assert(route->remaining);
                    }
                    assert(n<10u && rh->cpu.pc==(bit?0xd69cu:0xdbcfu));
                    assert(rh->cpu.sp==(bit?0xecu:0xeeu));
                    if(bit) assert(gr_word(&rh->bus,0x21ed,0xdbbfu) &&
                        !route->startup_low_jp_resume);
                    else {
                        ram[0x972]=0xffu;
                        for(unsigned k=0;k<3;k++) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(rh->cpu.pc==0x4578u && rh->cpu.sp==0xf0u &&
                            ram[0x972]==0 && !route->startup_low_jp_resume);
                    }
                }
                for(unsigned call=0;call<2;call++) {
                    rh->cpu=entry; memcpy(ram,before,sizeof before);
                    route->startup_low_jp_resume=true;
                    rh->cpu.pc=call?0xdbaau:0xdb94u;
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(rh->cpu.pc==(call?0xc64eu:0xc63du) && rh->cpu.sp==0xecu &&
                        gr_word(&rh->bus,0x21edu,call?0xdbacu:0xdb96u) &&
                        route->startup_low_jp_resume);
                    if(call) {
                        TheronV1ColdCpu c64e=rh->cpu;
                        uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
                        for(unsigned branch=0;branch<2;branch++) {
                            rh->cpu=c64e; memcpy(ram,saved,sizeof saved);
                            route->startup_low_jp_resume=true;
                            ram[0xdf9]=branch?0x80u:0u; ram[0xdb]=3;
                            ram[0x1ed]^=1u;
                            unsigned cycles=0;
                            assert(!gr_low_jp_c64e_step(&rh->bus,&rh->cpu,&cycles));
                            ram[0x1ed]^=1u;
                            unsigned steps=0;
                            while(rh->cpu.pc!=(branch?0xc658u:0xc66au) && steps++<8u) {
                                route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_STEP && route->remaining);
                            }
                            assert(steps<8u && rh->cpu.sp==0xecu &&
                                route->startup_low_jp_resume);
                            if(branch) assert(ram[0xe09]==5u);
                            else assert(rh->cpu.x==2u);
                            /* Execute the real JSR before handing off to its owner. */
                            route->remaining=0; ram[0x1ed]^=1u;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                THERON_BOOT_BRIDGE_BOUNDARY);
                            ram[0x1ed]^=1u; route->boundary=false; route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                THERON_BOOT_BRIDGE_STEP);
                            assert(rh->cpu.sp==0xeau &&
                                rh->cpu.pc==(branch?0x45ddu:0x5b60u) &&
                                gr_word(&rh->bus,0x21ebu,branch?0xc65au:0xc66cu) &&
                                route->startup_low_jp_resume==!branch);
                            if(!branch) {
                                rh->cpu.y=0; ram[0xc0b]=1; ram[0xc83]=0xff;
                                unsigned inner=0;
                                while(rh->cpu.pc!=0x5be4u && inner++<40u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(inner<40u && rh->cpu.pc==0x5be4u &&
                                    route->startup_low_jp_resume);
                                ram[0x1eb]^=1u; route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                ram[0x1eb]^=1u; route->boundary=false;
                                unsigned substeps=0;
                                while(rh->cpu.pc!=0x53efu && substeps++<10u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(substeps<10u && rh->cpu.sp==0xe3u &&
                                    gr_word(&rh->bus,0x21e4u,0x5bd4u) &&
                                    route->startup_low_jp_resume);
                                assert(theron_v1_native_scene_tile_helper_read(raw,len,md5,
                                    &route->game.scene_tile_helper));
                                ram[0x1e4]^=1u; route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                ram[0x1e4]^=1u; route->boundary=false;
                                ram[0x37]=0x1cu;
                                unsigned child=0;
                                while(rh->cpu.pc!=0x5bd5u && child++<1000u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(child<1000u && rh->cpu.sp==0xe5u &&
                                    !route->startup_reference_item_active &&
                                    route->startup_low_jp_resume);
                                child=0;
                                while(rh->cpu.pc!=0x5434u && child++<20u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(child<20u && rh->cpu.sp==0xe3u &&
                                    gr_word(&rh->bus,0x21e4u,0x5bdbu) &&
                                    !route->startup_reference_item_active);
                                child=0;
                                while(rh->cpu.pc!=0x5be7u && child++<1000u) {
                                    route->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(child<1000u && rh->cpu.sp==0xe7u &&
                                    !route->startup_reference_item_active);
                                TheronV1ColdCpu wrap=rh->cpu;
                                uint8_t wrap_ram[8192],wrap_mpr[8];
                                memcpy(wrap_ram,ram,sizeof wrap_ram);
                                memcpy(wrap_mpr,rh->bus.mpr,sizeof wrap_mpr);
                                const uint8_t kinds[]={0u,1u,4u,0xffu};
                                const uint16_t ends[]={0x5b7fu,0x5c1fu,0x52bbu,0x5b7fu};
                                for(unsigned k=0;k<4u;k++) {
                                    rh->cpu=wrap; rh->cpu.a=kinds[k];
                                    memcpy(ram,wrap_ram,sizeof wrap_ram);
                                    memcpy(rh->bus.mpr,wrap_mpr,sizeof wrap_mpr);
                                    route->startup_low_jp_resume=true;
                                    unsigned steps=0;
                                    while(rh->cpu.pc!=ends[k] && steps++<24u) {
                                        route->remaining=0;
                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                    }
                                    assert(steps<24u && rh->cpu.pc==ends[k]);
                                    assert(rh->cpu.sp==(k==2u?0xe5u:k==1u?0xe7u:0xe9u));
                                    assert(route->startup_low_jp_resume);
                                    if(k==2u) {
                                        assert(rh->cpu.sp==0xe5u &&
                                            gr_word(&rh->bus,0x21e6u,0x5c02u));
                                        TheronV1ColdCpu mask=rh->cpu;
                                        uint8_t mask_ram[8192],mask_mpr[8];
                                        memcpy(mask_ram,ram,sizeof mask_ram);
                                        memcpy(mask_mpr,rh->bus.mpr,sizeof mask_mpr);
                                        for(unsigned bit=0;bit<2u;bit++) {
                                            rh->cpu=mask; memcpy(ram,mask_ram,sizeof mask_ram);
                                            memcpy(rh->bus.mpr,mask_mpr,sizeof mask_mpr);
                                            route->startup_reference_item_active=false;
                                            ram[0x3a]=0x80u; ram[0x3b]=0x20u;
                                            ram[0x80]=bit?0x80u:0u;
                                            unsigned tail=0; bool mapped=false;
                                            while(rh->cpu.pc!=0x5b7fu && tail++<1000u) {
                                                /* Exercise both return branches independently
                                                 * of the bitmap builder's pointer data. */
                                                if(rh->cpu.pc==0x5c03u) {
                                                    rh->cpu.a=bit?0x80u:0u;
                                                    gr_nz(&rh->cpu,rh->cpu.a);
                                                }
                                                if(rh->cpu.pc==0x44e7u && gr_word(&rh->bus,
                                                    (uint16_t)(0x2100u|(uint8_t)(rh->cpu.sp+1u)),0x5c10u))
                                                    mapped=true;
                                                route->remaining=0;
                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                    THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(tail<1000u && mapped==(bit!=0u) &&
                                                rh->cpu.sp==0xe9u &&
                                                !route->startup_reference_item_active &&
                                                route->startup_low_jp_resume &&
                                                rh->bus.mpr[3]==mask_mpr[3]);
                                        }
                                    }
                                    if(k==1u) {
                                        unsigned tail=0;
                                        while(rh->cpu.pc!=0x5b7fu && tail++<200u) {
                                            route->remaining=0;
                                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(tail<200u && rh->cpu.sp==0xe9u &&
                                            route->startup_low_jp_resume);
                                        unsigned calls=0; tail=0;
                                        while(rh->cpu.pc!=0xc66du && tail++<2000u) {
                                            if(rh->cpu.pc==0x53efu || rh->cpu.pc==0x5434u) {
                                                ++calls;
                                                assert(gr_low_jp_5b80_frame(&rh->bus,&rh->cpu));
                                                ram[0x1e7]^=1u; route->remaining=0;
                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                                ram[0x1e7]^=1u; route->boundary=false;
                                            }
                                            route->remaining=0;
                                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(tail<2000u && calls==2u &&
                                            rh->cpu.sp==0xecu && route->startup_low_jp_resume);
                                        TheronV1ColdCpu after=rh->cpu;
                                        uint8_t after_ram[8192],after_mpr[8];
                                        memcpy(after_ram,ram,sizeof after_ram);
                                        memcpy(after_mpr,rh->bus.mpr,sizeof after_mpr);
                                        const uint8_t types[]={9u,7u,0u};
                                        for(unsigned t=0;t<3u;t++) {
                                            rh->cpu=after; memcpy(ram,after_ram,sizeof after_ram);
                                            memcpy(rh->bus.mpr,after_mpr,sizeof after_mpr);
                                            route->startup_low_jp_resume=true;
                                            unsigned n=0; bool typed=false;
                                            while(rh->cpu.pc!=0xc699u && n++<30u) {
                                                if(rh->cpu.pc==0xc675u) {
                                                    typed=true; rh->cpu.a=types[t];
                                                    gr_nz(&rh->cpu,rh->cpu.a);
                                                }
                                                route->remaining=0;
                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                    THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(n<30u && typed && rh->cpu.sp==0xecu &&
                                                route->startup_low_jp_resume &&
                                                ram[0xe09]==(t==0u?4u:t==1u?2u:0u));
                                            if(t==2u) assert(ram[0x36]==0xffu && ram[0x37]==0xffu);
                                            ram[0x36]=t==1u?0u:0xffu;
                                            ram[0x37]=t==2u?0xffu:0u;
                                            unsigned branch_steps=0;
                                            uint16_t target=t==2u?0xcaacu:0xc37eu;
                                            while(rh->cpu.pc!=target && branch_steps++<12u) {
                                                route->remaining=0;
                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                    THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(branch_steps<12u && rh->cpu.sp==0xeau &&
                                                !route->startup_low_jp_resume &&
                                                gr_word(&rh->bus,0x21ebu,t==2u?0xc6a7u:0xc6b4u));
                                            if(t!=2u) assert(rh->cpu.a==0u);
                                            if(t==2u) {
                                                assert(theron_v1_startup_far_source_read(raw,len,md5,
                                                    &route->startup_far_source));
                                                assert(route->startup_phase==START_FAR);
                                                ram[0x1ed]^=1u; route->remaining=0;
                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                                ram[0x1ed]^=1u; route->boundary=false;
                                                unsigned gateway=0;
                                                while(rh->cpu.pc!=0xd765u && gateway++<100u) {
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                }
                                                assert(gateway<100u && rh->bus.mpr[6]==0x6du &&
                                                    rh->cpu.sp==0xe5u &&
                                                    gr_word(&rh->bus,0x21e6u,0x4621u) &&
                                                    gr_word(&rh->bus,0x21e9u,0xcab0u) &&
                                                    gr_word(&rh->bus,0x21ebu,0xc6a7u));
                                                TheronV1ColdCpu entry=rh->cpu;
                                                uint8_t entry_ram[8192],entry_mpr[8];
                                                memcpy(entry_ram,ram,sizeof entry_ram);
                                                memcpy(entry_mpr,rh->bus.mpr,sizeof entry_mpr);
                                                for(unsigned trial=0;trial<2u;trial++) {
                                                    rh->cpu=entry;
                                                    memcpy(ram,entry_ram,sizeof entry_ram);
                                                    memcpy(rh->bus.mpr,entry_mpr,sizeof entry_mpr);
                                                    route->startup_phase=START_IDLE;
                                                    route->startup_low_jp_resume=true;
                                                    route->startup_saved_mpr6=0x6a;
                                                    for(unsigned i=0;i<64u;i++) {
                                                        ram[0xeba+i]=(trial && i%3u==0u)?0x19u:0x14u;
                                                        ram[0xe3a+i]=0x55; ram[0xe7a+i]=0x66;
                                                    }
                                                    ram[0x1e6]^=1u;
                                                    unsigned cycles=0;
                                                    assert(!gr_low_jp_d765_step(&rh->bus,&rh->cpu,&cycles));
                                                    ram[0x1e6]^=1u;
                                                    unsigned n=0;
                                                    while(rh->cpu.pc!=0x4622u && n++<1000u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<1000u && route->startup_phase==START_RESTORE &&
                                                        rh->cpu.sp==0xe7u && !route->startup_low_jp_resume);
                                                    for(unsigned i=0;i<64u;i++) {
                                                        bool match=trial && i%3u==0u;
                                                        assert(ram[0xeba+i]==(match?0u:0x14u));
                                                        assert(ram[0xe3a+i]==(match?0xffu:0x55u));
                                                        assert(ram[0xe7a+i]==(match?0xffu:0x66u));
                                                    }
                                                    n=0;
                                                    while(rh->cpu.pc!=0xcab1u && n++<10u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<10u && rh->cpu.sp==0xeau &&
                                                        rh->bus.mpr[6]==0x6au && route->startup_phase==START_FAR);
                                                    if(trial==0u) {
                                                        ram[0x1eb]^=1u; route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_BOUNDARY);
                                                        ram[0x1eb]^=1u; route->boundary=false;
                                                    }
                                                    n=0;
                                                    while(rh->cpu.pc!=0xd221u && n++<100u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<100u && rh->cpu.sp==0xe5u &&
                                                        rh->bus.mpr[6]==0x6bu &&
                                                        gr_word(&rh->bus,0x21e6u,0x4621u) &&
                                                        gr_word(&rh->bus,0x21e9u,0xcab5u) &&
                                                        gr_word(&rh->bus,0x21ebu,0xc6a7u));
                                                    assert(route->startup_low_jp_resume);
                                                    ram[0x1e6]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1e6]^=1u; route->boundary=false;
                                                    bool saw_scan=false, saw_restore=false, saw_mapper=false;
                                                    n=0;
                                                    while(rh->cpu.pc!=0x46d2u && n++<5000u) {
                                                        saw_scan|=rh->cpu.pc==0x46f9u;
                                                        saw_restore|=rh->cpu.pc==0xd25du;
                                                        saw_mapper|=rh->cpu.pc==0x44e7u;
                                                        route->remaining=0;
                                                        unsigned pc_before=rh->cpu.pc, sp_before=rh->cpu.sp;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                            fprintf(stderr,"D221 fail n=%u pc=%04x sp=%02x result=%d mpr3=%02x mpr6=%02x p=%02x\n",
                                                                n,pc_before,sp_before,result,rh->bus.mpr[3],rh->bus.mpr[6],rh->cpu.p);
                                                        assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<5000u && saw_scan && saw_restore && saw_mapper &&
                                                        rh->cpu.sp==0xe3u && route->startup_low_jp_resume &&
                                                        rh->bus.mpr[3]==0x6bu);
                                                    ram[0x1e4]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1e4]^=1u; route->boundary=false;
                                                    n=0;
                                                    while(rh->cpu.pc!=0xd225u && n++<5000u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<5000u && rh->cpu.sp==0xe5u &&
                                                        route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e6u,0x4621u));
                                                    n=0;
                                                    while(rh->cpu.pc!=0xd237u && n++<5000u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<5000u && rh->cpu.sp==0xe4u &&
                                                        route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e6u,0x4621u));
                                                    n=0; bool saw_inner=false,saw_final=false;
                                                    while(rh->cpu.pc!=0x4622u && n++<10000u) {
                                                        saw_inner|=rh->cpu.pc==0xd243u;
                                                        saw_final|=rh->cpu.pc==0x46f9u &&
                                                            rh->cpu.sp==0xe5u;
                                                        route->remaining=0;
                                                        unsigned pc_before=rh->cpu.pc,sp_before=rh->cpu.sp;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                            fprintf(stderr,"D237 fail n=%u pc=%04x sp=%02x result=%d\n",
                                                                n,pc_before,sp_before,result);
                                                        assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<10000u && saw_inner && saw_final &&
                                                        rh->cpu.sp==0xe7u && !route->startup_low_jp_resume &&
                                                        route->startup_phase==START_RESTORE &&
                                                        route->startup_saved_mpr6==0x6au);
                                                    n=0;
                                                    while(rh->cpu.pc!=0xcab6u && n++<20u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(n<20u && rh->cpu.sp==0xeau &&
                                                        rh->bus.mpr[6]==0x6au && route->startup_low_jp_resume &&
                                                        route->startup_phase==START_IDLE);
                                                    ram[0x1eb]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1eb]^=1u; route->boundary=false;
                                                    uint8_t counter=0;
                                                    assert(lus_r(&rh->bus,0x2926u,&counter));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xcab9u);
                                                    uint8_t incremented=0;
                                                    assert(lus_r(&rh->bus,0x2926u,&incremented) &&
                                                        incremented==(uint8_t)(counter+1u));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0x4526u &&
                                                        rh->cpu.sp==0xe8u && route->startup_phase==START_WAIT &&
                                                        gr_word(&rh->bus,0x21e9u,0xcabbu));
                                                    route->startup_wait_next=route->startup_wait_return=0;
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0x4527u &&
                                                        rh->cpu.sp==0xe7u);
                                                    /* Exercise the authentic polling loop. The
                                                     * controlled timer change represents the
                                                     * IRQ-owned $28B7 tick at an instruction
                                                     * boundary, not a simulated game result. */
                                                    uint8_t tick=0;
                                                    assert(lus_r(&rh->bus,0x28b7u,&tick));
                                                    for(unsigned wi=0;wi<4u;wi++) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(rh->cpu.pc==0x452bu && rh->cpu.sp==0xe7u &&
                                                        (rh->cpu.p&2u));
                                                    assert(lus_w(&rh->bus,0x28b7u,(uint8_t)(tick+1u)));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0x452eu &&
                                                        !(rh->cpu.p&2u));
                                                    for(unsigned wi=0;wi<3u;wi++) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(rh->cpu.pc==0xcabcu && rh->cpu.sp==0xeau &&
                                                        route->startup_phase==START_IDLE &&
                                                        route->startup_low_jp_resume);
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc6a8u &&
                                                        rh->cpu.sp==0xecu && route->startup_low_jp_resume);
                                                    uint8_t before=0;
                                                    assert(lus_r(&rh->bus,0x2926u,&before));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc6abu);
                                                    assert(lus_r(&rh->bus,0x2926u,&incremented) &&
                                                        incremented==(uint8_t)(before+1u));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc63du &&
                                                        rh->cpu.sp==0xeau && route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21ebu,0xc6adu));
                                                    ram[0x1ebu]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1ebu]^=1u; route->boundary=false;
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc12cu &&
                                                        rh->cpu.sp==0xe8u && gr_word(&rh->bus,0x21e9u,0xc63fu));
                                                    route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0x453au &&
                                                        rh->cpu.sp==0xe6u && route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e7u,0xc12eu));
                                                    uint8_t old1,old2;
                                                    assert(lus_r(&rh->bus,0x2e1au,&old1) &&
                                                        lus_r(&rh->bus,0x2e1bu,&old2));
                                                    assert(lus_w(&rh->bus,0x2e1au,0x12u) &&
                                                        lus_w(&rh->bus,0x2e1bu,0xffu));
                                                    unsigned inline_steps=0;
                                                    while(rh->cpu.pc!=0x5142u && inline_steps++<100u) {
                                                        route->remaining=0;
                                                        unsigned pc=rh->cpu.pc;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP)
                                                            fprintf(stderr,"inline fail %04x sp %02x\n",pc,rh->cpu.sp);
                                                        assert(result==THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    assert(inline_steps<100u && rh->cpu.sp==0xe4u &&
                                                        route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e5u,0xc14cu));
                                                    ram[0x1ebu]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1ebu]^=1u; route->boundary=false;
                                                    unsigned builder_steps=0;
                                                    while(rh->cpu.pc!=0x44e7u && builder_steps++<20u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                    }
                                                    assert(builder_steps<20u && rh->cpu.sp==0xe2u &&
                                                        route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e3u,0x514au));
                                                    uint8_t mapper_base, mapper_p=rh->cpu.p;
                                                    uint8_t mapper_mpr=rh->bus.mpr[3];
                                                    assert(lus_r(&rh->bus,0x2000u,&mapper_base));
                                                    assert(lus_w(&rh->bus,0x2000u,0x5cu));
                                                    ram[0x1e3u]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1e3u]^=1u; route->boundary=false;
                                                    unsigned mapper_steps=0;
                                                    while(rh->cpu.pc!=0x514bu && mapper_steps++<20u) {
                                                        route->remaining=0;
                                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                            THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    assert(mapper_steps==8u && rh->cpu.sp==0xe4u &&
                                                        rh->cpu.p==(uint8_t)(mapper_p&~0x10u) && rh->cpu.a==0x0cu &&
                                                        rh->bus.mpr[3]==0x68u);
                                                    while(rh->cpu.pc!=0x59b9u && mapper_steps++<30u) {
                                                        route->remaining=0;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP)
                                                            fprintf(stderr,"builder failed pc=%04x sp=%02x result=%d\n",rh->cpu.pc,rh->cpu.sp,result);
                                                        assert(result==THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    assert(mapper_steps<30u && rh->cpu.sp==0xe1u &&
                                                        !route->startup_low_jp_resume &&
                                                        gr_word(&rh->bus,0x21e2u,0x515fu) &&
                                                        gr_word(&rh->bus,0x21e5u,0xc14cu));
                                                    ram[0x1e2u]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1e2u]^=1u; route->boundary=false;
                                                    unsigned product_steps=0;
                                                    while(rh->cpu.pc!=0x5160u && product_steps++<1000u) {
                                                        route->remaining=0;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP)
                                                            fprintf(stderr,"product/return failed pc=%04x sp=%02x result=%d\n",rh->cpu.pc,rh->cpu.sp,result);
                                                        assert(result==THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    assert(product_steps<1000u && rh->cpu.sp==0xe3u);
                                                    unsigned return_steps=0;
                                                    while(rh->cpu.pc!=0xc14du && return_steps++<60u) {
                                                        route->remaining=0;
                                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                                        if(result!=THERON_BOOT_BRIDGE_STEP) {
                                                            fprintf(stderr,"return fail pc=%04x sp=%02x p=%02x mpr3=%02x result=%d stack:",rh->cpu.pc,rh->cpu.sp,rh->cpu.p,rh->bus.mpr[3],result);
                                                            for(unsigned q=1;q<=12;q++){uint8_t v=0; lus_r(&rh->bus,(uint16_t)(0x2100u|(uint8_t)(rh->cpu.sp+q)),&v); fprintf(stderr," %02x",v);}
                                                            fprintf(stderr,"\n");
                                                        }
                                                        assert(result==THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    assert(return_steps<60u && rh->cpu.sp==0xe6u);
                                                    /* The resumed display writes its cursor and
                                                     * scans the next source record. */
                                                    uint8_t c14d_ram[8192], old_previous=route->previous;
                                                    TheronV1ColdCpu c14d_cpu=rh->cpu;
                                                    memcpy(c14d_ram,ram,sizeof c14d_ram);
                                                    ram[0x1e7u]^=1u; route->remaining=0;
                                                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                        THERON_BOOT_BRIDGE_BOUNDARY);
                                                    ram[0x1e7u]^=1u; route->boundary=false;
                                                    for(unsigned branch=0;branch<3;branch++) {
                                                        memcpy(ram,c14d_ram,sizeof c14d_ram);
                                                        rh->cpu=c14d_cpu; route->remaining=0;
                                                        assert(lus_w(&rh->bus,0x203au,0) &&
                                                            lus_w(&rh->bus,0x203bu,0x22u) &&
                                                            lus_w(&rh->bus,0x2e0au,branch==0?0xffu:0x12u) &&
                                                            lus_w(&rh->bus,0x2e0bu,0xffu) &&
                                                            lus_w(&rh->bus,0x20bbu,branch==2?0:1));
                                                        unsigned n=0;
                                                        uint16_t end=branch==0?0xc1c3u:branch==1?0xc189u:0xc1acu;
                                                        while(rh->cpu.pc!=end && n++<80u) {
                                                            route->remaining=0;
                                                            int result=theron_v1_native_boot_bridge_step(route,1000);
                                                            if(result!=THERON_BOOT_BRIDGE_STEP)
                                                                fprintf(stderr,"C14D failed pc=%04x sp=%02x result=%d\n",
                                                                    rh->cpu.pc,rh->cpu.sp,result);
                                                            assert(result==THERON_BOOT_BRIDGE_STEP);
                                                        }
                                                        uint8_t lo,hi,first,last;
                                                        assert(n<80u && rh->cpu.sp==(branch?0xe5u:0xe6u) &&
                                                            lus_r(&rh->bus,0x20b6u,&lo) &&
                                                            lus_r(&rh->bus,0x20b7u,&hi) &&
                                                            lo==0 && hi==0x22u &&
                                                            lus_r(&rh->bus,0x2202u,&first) &&
                                                            lus_r(&rh->bus,0x2203u,&last) &&
                                                            first==0xfeu && last==0xffu);
                                                        unsigned next=0;
                                                        uint16_t handoff=branch==0?0xc16cu:branch==1?0x5142u:0xc1b6u;
                                                        while(rh->cpu.pc!=handoff && next++<20u) {
                                                            route->remaining=0;
                                                            int result=theron_v1_native_boot_bridge_step(route,1000);
                                                            if(result!=THERON_BOOT_BRIDGE_STEP)
                                                                fprintf(stderr,"C189 failed pc=%04x sp=%02x result=%d\n",
                                                                    rh->cpu.pc,rh->cpu.sp,result);
                                                            assert(result==THERON_BOOT_BRIDGE_STEP);
                                                        }
                                                        assert(next<20u);
                                                        if(branch==1) {
                                                            assert(rh->cpu.sp==0xe3u &&
                                                                gr_word(&rh->bus,0x21e4u,0xc18bu) &&
                                                                gr_word(&rh->bus,0x21e7u,0x4577u));
                                                            ram[0x1e4u]^=1u; route->remaining=0;
                                                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                                THERON_BOOT_BRIDGE_BOUNDARY);
                                                            ram[0x1e4u]^=1u; route->boundary=false;
                                                            unsigned build=0;
                                                            while(rh->cpu.pc!=0x59b9u && build++<40u) {
                                                                route->remaining=0;
                                                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                                    THERON_BOOT_BRIDGE_STEP);
                                                            }
                                                            assert(build<40u && rh->cpu.sp==0xe0u &&
                                                                gr_word(&rh->bus,0x21e1u,0x515fu) &&
                                                                gr_word(&rh->bus,0x21e4u,0xc18bu) &&
                                                                gr_word(&rh->bus,0x21e7u,0x4577u));
                                                        } else if(branch==0) {
                                                            assert(rh->cpu.sp==0xe6u && rh->cpu.x==2u);
                                                        } else {
                                                            assert(rh->cpu.sp==0xe5u &&
                                                                rh->cpu.x==0xffu && rh->cpu.y==0u);
                                                        }
                                                    }
                                                    memcpy(ram,c14d_ram,sizeof c14d_ram);
                                                    rh->cpu=c14d_cpu; route->previous=old_previous;
                                                    route->remaining=0;

                                                    assert(lus_w(&rh->bus,0x2000u,mapper_base) &&
                                                        theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,mapper_mpr));
                                                    uint8_t copied1,copied2;
                                                    assert(lus_r(&rh->bus,0x2036u,&copied1) &&
                                                        lus_r(&rh->bus,0x2037u,&copied2) &&
                                                        copied1==0x12u && copied2==0xffu);
                                                    assert(lus_w(&rh->bus,0x2e1au,old1) &&
                                                        lus_w(&rh->bus,0x2e1bu,old2));
                                                    assert(lus_w(&rh->bus,0x28b7u,tick));
                                                    /* Restore the fixture's prior phase before
                                                     * testing the independent caller below. */
                                                    route->startup_phase=START_RESTORE;
                                                    route->startup_wait_next=route->startup_wait_return=0;

                                                }

                                            }


                                        }

                                    }
                                    if(k==1u) {
                                        TheronV1ColdCpu tail=wrap;
                                        tail.a=0x0eu; rh->cpu=tail;
                                        memcpy(ram,wrap_ram,sizeof wrap_ram);
                                        memcpy(rh->bus.mpr,wrap_mpr,sizeof wrap_mpr);
                                        route->startup_low_jp_resume=true;
                                        unsigned steps2=0;
                                        while(rh->cpu.pc!=0x5287u && steps2++<30u) {
                                            route->remaining=0;
                                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(steps2<30u && rh->cpu.sp==0xe5u);
                                        ram[0x1e6]^=1u; route->remaining=0;
                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                            THERON_BOOT_BRIDGE_BOUNDARY);
                                        ram[0x1e6]^=1u; route->boundary=false;
                                        steps2=0;
                                        while(rh->cpu.pc!=0x5c26u && steps2++<1000u) {
                                            route->remaining=0;
                                            assert(theron_v1_native_boot_bridge_step(route,1000)==
                                                THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(steps2<1000u && !route->startup_reference_item_active);
                                    }
                                }

                            }
                        }
                        rh->cpu=c64e; memcpy(ram,saved,sizeof saved);
                    }
                    if(!call) {
                        route->remaining=0; ram[0x1ed]^=1u;
                        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_BOUNDARY);
                        ram[0x1ed]^=1u;
                        route->boundary=false;
                        route->remaining=0;
                        { unsigned pc=rh->cpu.pc; int r=theron_v1_native_boot_bridge_step(route,1000); if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"FAIL pc=%04x sp=%02x\n",pc,rh->cpu.sp); assert(r==THERON_BOOT_BRIDGE_STEP); }
                        assert(rh->cpu.pc==0xc12cu && rh->cpu.sp==0xeau &&
                            gr_word(&rh->bus,0x21ebu,0xc63fu));
                        route->remaining=0;
                        { unsigned pc=rh->cpu.pc; int r=theron_v1_native_boot_bridge_step(route,1000); if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"FAIL pc=%04x sp=%02x\n",pc,rh->cpu.sp); assert(r==THERON_BOOT_BRIDGE_STEP); }
                        assert(rh->cpu.pc==0x453au && rh->cpu.sp==0xe8u &&
                            gr_word(&rh->bus,0x21e9u,0xc12eu) && route->startup_low_jp_resume);
                        unsigned count=0;
                        while (rh->cpu.pc!=0xc130u && count++<2000u) {
                            route->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(rh->cpu.pc==0xc130u && rh->cpu.sp==0xe8u &&
                            route->startup_low_jp_resume);
                        TheronV1ColdCpu at_c130=rh->cpu;
                        uint8_t c130_ram[8192]; memcpy(c130_ram,ram,sizeof c130_ram);
                        assert(gr_low_jp_c130_frame(&rh->bus));
                        ram[0x1eau]^=1u;
                        unsigned cyc=0;
                        assert(!gr_low_jp_c130_step(&rh->bus,&rh->cpu,&cyc));
                        ram[0x1eau]^=1u;
                        for(unsigned branch=0;branch<3;branch++) {
                            rh->cpu=at_c130; memcpy(ram,c130_ram,sizeof c130_ram);
                            route->startup_low_jp_resume=true;
                            ram[0xe1a]=branch==1u?0x12u:0xffu;
                            ram[0xe1b]=branch==2u?0x34u:0xffu;
                            count=0;
                            while(rh->cpu.pc!=0x4578u && rh->cpu.pc!=0xc143u &&
                                  count++<20u) {
                                route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                                assert(route->remaining);
                            }
                            assert(count<20u && ram[0xbb]==1u);
                            assert(rh->cpu.pc==(branch?0xc143u:0x4578u));
                            if(branch) {
                                assert(gr_low_jp_c130_tii(&route->tia,&rh->bus,&rh->cpu,3u));
                                assert(route->tia.src==0x2e1au && route->tia.dst==0x2036u &&
                                    route->tia.len==2u && route->tia.mode==3u);
                                route->tia=(TheronV1NativeLoadedTia){0};
                            } else {
                                assert(route->startup_low_jp_resume && rh->cpu.sp==0xeau);
                                unsigned n=0;
                                while(rh->cpu.pc!=0xc640u && n++<30u) {
                                    route->remaining=0;
                                    { unsigned pc=rh->cpu.pc; int r=theron_v1_native_boot_bridge_step(route,1000);
                                      if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"RESTORE FAIL pc=%04x sp=%02x d6=%02x y=%02x a=%02x\n",pc,rh->cpu.sp,ram[0xd6],rh->cpu.y,rh->cpu.a);
                                      assert(r==THERON_BOOT_BRIDGE_STEP); }
                                    assert(route->remaining);
                                }
                                assert(n<30u && rh->cpu.pc==0xc640u && rh->cpu.sp==0xecu &&
                                    !route->startup_low_jp_resume);
                                /* The second $C63D call leaves $C6AD and
                                 * $DBAC above the fixed $4577 frame. */
                                uint8_t at_return[8192];
                                memcpy(at_return,ram,sizeof at_return);
                                TheronV1ColdCpu direct=rh->cpu;
                                rh->cpu.sp=0xeau;
                                assert(lus_w(&rh->bus,0x21ebu,0xadu) &&
                                    lus_w(&rh->bus,0x21ecu,0xc6u) &&
                                    lus_w(&rh->bus,0x21edu,0xacu) &&
                                    lus_w(&rh->bus,0x21eeu,0xdbu));
                                route->startup_low_jp_resume=true;
                                ram[0x1edu]^=1u; route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                ram[0x1edu]^=1u; route->boundary=false;
                                ram[0xdb]=3u; route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc642u &&
                                    rh->cpu.x==3u && route->remaining);
                                route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xc643u &&
                                    rh->cpu.x==2u && !route->startup_low_jp_resume &&
                                    route->startup_phase==START_FAR);
                                unsigned gateway=0;
                                while(rh->cpu.pc!=0x4b1du && gateway++<80u) {
                                    route->remaining=0;
                                    unsigned pc=rh->cpu.pc;
                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                    if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                        fprintf(stderr,"C643 gateway pc=%04x next=%04x sp=%02x phase=%u result=%d step=%u mpr6=%02x caller=%04x active=%d\n",
                                            pc,rh->cpu.pc,rh->cpu.sp,route->startup_phase,result,gateway,rh->bus.mpr[6],route->startup_far.caller,route->startup_far.active);
                                    assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                }
                                assert(gateway<80u && route->startup_phase==START_IDLE &&
                                    rh->bus.mpr[6]==0x6au && rh->cpu.sp==0xe5u &&
                                    gr_word(&rh->bus,0x21e6u,0x4621u) &&
                                    gr_word(&rh->bus,0x21e9u,0xc647u) &&
                                    gr_word(&rh->bus,0x21ebu,0xc6adu));
                                TheronV1ColdCpu at_4b1d=rh->cpu;
                                uint8_t at_glyph[8192]; memcpy(at_glyph,ram,sizeof at_glyph);
                                uint8_t at_mpr[8]; memcpy(at_mpr,rh->bus.mpr,sizeof at_mpr);
                                ram[0x1e9]^=1u; route->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(route,1000)==
                                    THERON_BOOT_BRIDGE_BOUNDARY);
                                ram[0x1e9]^=1u; route->boundary=false;
                                for(unsigned branch=0;branch<2;branch++) {
                                    rh->cpu=at_4b1d; memcpy(ram,at_glyph,sizeof at_glyph);
                                    memcpy(rh->bus.mpr,at_mpr,sizeof at_mpr);
                                    route->startup_low_jp_resume=true;
                                    assert(lus_w(&rh->bus,0x2efau,branch?1u:0u));
                                    unsigned count=0; bool ticked=false;
                                    uint16_t end=branch?0x4b3fu:0x4b29u;
                                    while(rh->cpu.pc!=end && count++<100u) {
                                        if(rh->cpu.pc==0x452bu && !ticked) {
                                            ram[0x8b7]++; ticked=true;
                                        }
                                        route->remaining=0;
                                        int result=theron_v1_native_boot_bridge_step(route,1000);
                                        if(result!=THERON_BOOT_BRIDGE_STEP)
                                            fprintf(stderr,"4B1D failed pc=%04x sp=%02x phase=%u result=%d\n",
                                                rh->cpu.pc,rh->cpu.sp,route->startup_phase,result);
                                        assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                    }
                                    assert(count<100u && ticked && rh->cpu.sp==0xe4u &&
                                        route->startup_low_jp_resume);
                                    /* Exercise both outcomes of the indexed record
                                     * test after the saved X is restored. */
                                    unsigned choices=branch?2u:1u;
                                    TheronV1ColdCpu at_branch=rh->cpu;
                                    uint8_t branch_ram[8192]; memcpy(branch_ram,ram,sizeof branch_ram);
                                    for(unsigned choice=0;choice<choices;choice++) {
                                        rh->cpu=at_branch; memcpy(ram,branch_ram,sizeof branch_ram);
                                        memcpy(rh->bus.mpr,at_mpr,sizeof at_mpr);
                                        route->startup_low_jp_resume=true;
                                        uint8_t saved_x=0;
                                        assert(lus_r(&rh->bus,0x21e5u,&saved_x));
                                        if(branch) assert(lus_w(&rh->bus,
                                            (uint16_t)(0x2963u+saved_x),choice?1u:0u));
                                        unsigned next=0;
                                        uint16_t target=branch && !choice?0x48a8u:0x4505u;
                                        while(rh->cpu.pc!=target && next++<8u) {
                                            route->remaining=0;
                                            int result=theron_v1_native_boot_bridge_step(route,1000);
                                            if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                fprintf(stderr,"4b29 branch=%u choice=%u pc=%04x sp=%02x result=%d rem=%llu\n",
                                                    branch,choice,rh->cpu.pc,rh->cpu.sp,result,
                                                    (unsigned long long)route->remaining);
                                            assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(next<8u && route->startup_low_jp_resume);
                                        assert(rh->cpu.sp==(branch?0xe2u:0xe0u));
                                        assert(gr_word(&rh->bus,branch?0x21e3u:0x21e1u,
                                            branch?(choice?0x4b4au:0x4b58u):0x4b10u));
                                        if(!branch) assert(gr_word(&rh->bus,0x21e3u,0x4b2au));
                                        else assert(rh->cpu.x==saved_x);
                                        uint16_t handoff=branch?(choice?0x4b4bu:0xb920u):0x4b11u;
                                        unsigned mapped=0;
                                        while(rh->cpu.pc!=handoff && mapped++<20u) {
                                            route->remaining=0;
                                            int result=theron_v1_native_boot_bridge_step(route,1000);
                                            if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                fprintf(stderr,"4b mapper branch=%u choice=%u pc=%04x sp=%02x result=%d\n",
                                                    branch,choice,rh->cpu.pc,rh->cpu.sp,result);
                                            assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(mapped<20u);
                                        assert(route->startup_low_jp_resume);
                                        assert(rh->cpu.sp==(branch && choice?0xe4u:0xe2u));
                                        uint16_t final=branch && choice?0xc1dfu:0xb920u;
                                        unsigned resumed=0;
                                        while(rh->cpu.pc!=final && resumed++<32u) {
                                            route->remaining=0;
                                            int result=theron_v1_native_boot_bridge_step(route,1000);
                                            if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                fprintf(stderr,"4b continue branch=%u choice=%u pc=%04x sp=%02x result=%d\n",
                                                    branch,choice,rh->cpu.pc,rh->cpu.sp,result);
                                            assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                        }
                                        assert(resumed<32u && route->startup_low_jp_resume==(final==0xb920u));
                                        assert(rh->cpu.sp==(branch?0xe2u:0xe0u));
                                        assert(gr_word(&rh->bus,branch?0x21e3u:0x21e1u,
                                            branch?(choice?0x4b4du:0x4b58u):0x4b16u));
                                        if(final==0xb920u) {
                                            uint8_t expected[21],actual;
                                            for(unsigned j=0;j<21;j++)
                                                assert(lus_r(&rh->bus,(uint16_t)(0x20a7u+j),&expected[j]));
                                            unsigned transfer=0;
                                            while(rh->cpu.pc!=0x5981u && transfer++<1000u) {
                                                route->remaining=0;
                                                int result=theron_v1_native_boot_bridge_step(route,1000);
                                                assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                    result==THERON_BOOT_BRIDGE_FRAME);
                                            }
                                            assert(transfer<1000u && !route->tia.active &&
                                                route->startup_low_jp_resume &&
                                                rh->cpu.sp==(branch?0xe0u:0xdeu));
                                            assert(gr_word(&rh->bus,branch?0x21e1u:0x21dfu,0xb929u));
                                            for(unsigned j=0;j<21;j++) {
                                                assert(lus_r(&rh->bus,(uint16_t)(0x2f2cu+j),&actual));
                                                assert(actual==expected[j]);
                                            }
                                            unsigned inline_steps=0;
                                            while(rh->cpu.pc!=0xb92au && inline_steps++<40u) {
                                                route->remaining=0;
                                                int result=theron_v1_native_boot_bridge_step(route,1000);
                                                if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                    fprintf(stderr,"4b inline branch=%u pc=%04x sp=%02x result=%d\n",
                                                        branch,rh->cpu.pc,rh->cpu.sp,result);
                                                assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(inline_steps<40u && route->startup_low_jp_resume);
                                            assert(rh->cpu.sp==(branch?0xe2u:0xe0u));
                                            uint16_t descriptor=branch?0x4b58u:0x4b16u;
                                            assert(gr_word(&rh->bus,0x2001u,descriptor));
                                            assert(gr_word(&rh->bus,0x2003u,0xb92au));
                                            uint8_t width,height;
                                            assert(lus_r(&rh->bus,descriptor+4u,&width));
                                            assert(lus_r(&rh->bus,descriptor+5u,&height));
                                            uint16_t next_pc=width && height?0xb8c3u:0xb985u;
                                            unsigned prefix=0;
                                            while(rh->cpu.pc!=next_pc && prefix++<24u) {
                                                route->remaining=0;
                                                int result=theron_v1_native_boot_bridge_step(route,1000);
                                                if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                    fprintf(stderr,"4b bitmap branch=%u pc=%04x sp=%02x result=%d\n",
                                                        branch,rh->cpu.pc,rh->cpu.sp,result);
                                                assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                            }
                                            assert(prefix<24u && route->startup_low_jp_resume);
                                            assert(rh->cpu.sp==(uint8_t)((branch?0xe2u:0xe0u)-
                                                (next_pc==0xb8c3u?2u:0u)));
                                            if(next_pc==0xb8c3u)
                                                assert(gr_word(&rh->bus,branch?0x21e1u:0x21dfu,0xb945u));
                                            uint16_t endpoint=next_pc==0xb8c3u?0xb946u:0x59a3u;
                                            unsigned rect=0;
                                            while(rh->cpu.pc!=endpoint && rect++<1000u) {
                                                route->remaining=0;
                                                int result=theron_v1_native_boot_bridge_step(route,1000);
                                                if(result!=THERON_BOOT_BRIDGE_STEP &&
                                                   result!=THERON_BOOT_BRIDGE_FRAME)
                                                    fprintf(stderr,"4b rect branch=%u pc=%04x sp=%02x result=%d\n",
                                                        branch,rh->cpu.pc,rh->cpu.sp,result);
                                                assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                    result==THERON_BOOT_BRIDGE_FRAME);
                                            }
                                            assert(rect<1000u && !route->tia.active &&
                                                route->startup_low_jp_resume==(endpoint==0xb946u) &&
                                                rh->cpu.sp==(branch?0xe2u:0xe0u));
                                            if(endpoint==0xb946u) {
                                                unsigned row=0;
                                                while(rh->cpu.pc!=0xb8a9u && rh->cpu.pc!=0xb8f8u &&
                                                      row++<24u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                        fprintf(stderr,"4b row branch=%u pc=%04x sp=%02x result=%d\n",
                                                            branch,rh->cpu.pc,rh->cpu.sp,result);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                }
                                                assert(row<24u && route->startup_low_jp_resume);
                                                if(rh->cpu.pc==0xb8a9u)
                                                    assert(gr_word(&rh->bus,branch?0x21dfu:0x21ddu,0xb8f4u));
                                                assert(gr_word(&rh->bus,branch?0x21e1u:0x21dfu,0xb947u));
                                                unsigned loop=0;
                                                while(rh->cpu.pc!=0xb8f8u && loop++<1000u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    if(result!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                                                        fprintf(stderr,"4b loop pc=%04x sp=%02x result=%d\n",
                                                            rh->cpu.pc,rh->cpu.sp,result);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
                                                }
                                                assert(loop<1000u);
                                                uint8_t rowlo,rowhi,got;
                                                assert(lus_r(&rh->bus,0x20aau,&rowlo) &&
                                                       lus_r(&rh->bus,0x20abu,&rowhi));
                                                unsigned transfer=0;
                                                while(rh->cpu.pc!=0xb8ffu && transfer++<1000u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                        result==THERON_BOOT_BRIDGE_FRAME);
                                                }
                                                assert(transfer<1000u && !route->tia.active &&
                                                    route->startup_low_jp_resume);
                                                assert(lus_r(&rh->bus,0x20b4u,&got) && got==rowlo);
                                                assert(lus_r(&rh->bus,0x20b5u,&got) && got==rowhi);
                                                assert(theron_v1_selected_pixel_read(raw,len,md5,
                                                    &route->startup_pixel_source));
                                                unsigned writer=0;
                                                while(rh->cpu.pc!=0xb9cdu && rh->cpu.pc!=0xb9f0u &&
                                                      writer++<5000u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    if(result!=THERON_BOOT_BRIDGE_STEP &&
                                                       result!=THERON_BOOT_BRIDGE_FRAME)
                                                        fprintf(stderr,"4b pixel pc=%04x sp=%02x result=%d\n",
                                                            rh->cpu.pc,rh->cpu.sp,result);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                        result==THERON_BOOT_BRIDGE_FRAME);
                                                }
                                                assert(writer<5000u && !route->tia.active &&
                                                    route->startup_low_jp_resume);
                                                assert(rh->cpu.pc==0xb9cdu &&
                                                    rh->cpu.sp==(branch?0xe0u:0xdeu));
                                                assert(gr_word(&rh->bus,branch?0x21e1u:0x21dfu,0xb95au));
                                                assert(theron_v1_selected_bitmap_read(raw,len,md5,
                                                    &route->startup_bitmap_source));
                                                unsigned mask=0;
                                                while(rh->cpu.pc!=0xb95bu && mask++<5000u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    if(result!=THERON_BOOT_BRIDGE_STEP &&
                                                       result!=THERON_BOOT_BRIDGE_FRAME)
                                                        fprintf(stderr,"4b mask pc=%04x sp=%02x result=%d\n",
                                                            rh->cpu.pc,rh->cpu.sp,result);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                        result==THERON_BOOT_BRIDGE_FRAME);
                                                }
                                                assert(mask<5000u && !route->tia.active &&
                                                    route->startup_low_jp_resume &&
                                                    rh->cpu.sp==(branch?0xe2u:0xe0u));
                                                assert(theron_v1_selected_rect_address_read(raw,len,md5,
                                                    &route->startup_rect_source));
                                                unsigned tail=0;
                                                while(rh->cpu.pc!=0x59a3u && tail++<500000u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    if(result!=THERON_BOOT_BRIDGE_STEP &&
                                                       result!=THERON_BOOT_BRIDGE_FRAME)
                                                        fprintf(stderr,"4b tail pc=%04x sp=%02x result=%d\n",
                                                            rh->cpu.pc,rh->cpu.sp,result);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                        result==THERON_BOOT_BRIDGE_FRAME);
                                                    if(result==THERON_BOOT_BRIDGE_FRAME)
                                                        assert(theron_v1_host_audio_clock_next_frame(&clock));
                                                    if(audio.pending>512u) {
                                                        int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                                                        assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                                                            THERON_V1_ADPCM_MIX_MAX)>0u);
                                                    }
                                                }
                                                assert(tail<500000u && !route->tia.active &&
                                                    route->startup_low_jp_resume &&
                                                    rh->cpu.sp==(branch?0xe2u:0xe0u));
                                                unsigned mapper=0;
                                                while(rh->cpu.pc!=0x4b1cu && rh->cpu.pc!=0x4b5eu &&
                                                      mapper++<20u) {
                                                    route->remaining=0;
                                                    int result=theron_v1_native_boot_bridge_step(route,1000);
                                                    assert(result==THERON_BOOT_BRIDGE_STEP ||
                                                        result==THERON_BOOT_BRIDGE_FRAME);
                                                }
                                                assert(mapper<20u && !route->startup_low_jp_resume &&
                                                    rh->cpu.pc==(branch?0x4b5eu:0x4b1cu) &&
                                                    rh->cpu.sp==(branch?0xe4u:0xe2u));
                                                assert(gr_word(&rh->bus,0x2003u,rh->cpu.pc));


                                            }
                                        }
                                    }
                                }
                                route->startup_phase=START_IDLE;
                                route->startup_wait_next=route->startup_wait_return=0;
                                memcpy(rh->bus.mpr,at_mpr,sizeof at_mpr);
                                memcpy(ram,at_return,sizeof at_return);
                                rh->cpu=direct;
                            }
                        }
                    }
                }
                rh->cpu=entry; memcpy(ram,before,sizeof before);
                route->startup_low_jp_resume=true; rh->cpu.pc=0xdba3u;
                route->remaining=0;
                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(rh->cpu.pc==0x45ddu && rh->cpu.sp==0xec &&
                    gr_word(&rh->bus,0x21edu,0xdba5u) && !route->startup_low_jp_resume);
                memcpy(ram,before,sizeof before); rh->cpu=entry;
            }
        }




    }
    memcpy(ram,original,sizeof original); free(vdc); free(route);
}

/* The gateway test retains the real inline descriptor and selected
 * caller frame. The glyph body is tested by its own owners. */
static void live_jp_far_bridge_test(TheronV1SceneColdHost *host,
    const TheronV1StartupFarSource *far,const TheronV1GlyphTargetSource *glyph,
    const uint8_t *raw,size_t len,const char *md5)
{
    uint8_t *ram=host->bus.storage.main_ram, original[8192];
    memcpy(original,ram,sizeof original);
    static const uint8_t frame[]={
      0xeb,0x5d,0x17,0xa4,0x2e,0xa1,0,0,0xaa,0xa4,0,0x54,0x5e,
      0x70,0x71,0,0,0,0,0x77,0x45,0x5c,0xd1,0x77,0x45,
      0x21,0x46,0x6a,0x30,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,
      0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={.line=&line};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
    assert(vdc); theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    route->stage.runtime.host=*host;
    TheronV1SceneColdHost *rh=&route->stage.runtime.host;
    rh->bound=true;
    route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
    route->phase=BOOT_LOADED; route->startup_ready=true;
    route->startup_far_source=*far; route->startup_glyph_target_source=*glyph;
    assert(theron_v1_selected_pixel_read(raw,len,md5,&route->startup_pixel_source));
    assert(theron_v1_selected_bitmap_read(raw,len,md5,&route->startup_bitmap_source));
    assert(theron_v1_selected_rect_address_read(raw,len,md5,&route->startup_rect_source));
    route->startup_live_jp_glyph_far=true; route->startup_phase=START_FAR;
    route->startup_far=(TheronV1StartupFarEntry){.next_pc=0x45dd,.caller=0x5de9,
      .saved_mpr6=0x6c,.active=true};
    route->speed=THERON_CPU_CLOCK_HIGH;
    rh->bus.mpr[0]=0xff; rh->bus.mpr[1]=0xf8; rh->bus.mpr[2]=0x68;
    rh->bus.mpr[3]=0x6f; rh->bus.mpr[4]=0x70; rh->bus.mpr[5]=0x71;
    rh->bus.mpr[6]=0x6c; rh->bus.mpr[7]=0;
    ram[0]=0x68; memcpy(ram+0x1d1,frame,sizeof frame);
    ram[1]=0xea; ram[2]=0xd1; ram[3]=0x3d; ram[4]=0x5e;
    rh->cpu=(TheronV1ColdCpu){.pc=0x45dd,.sp=0xd0,.p=4,.a=1,.x=5,.y=6};
    StartupBus ctx={&rh->bus,false};
    TheronV1HostCpuIrqBus io={.context=&ctx,.peek=startup_read};
    assert(live_jp_far_host_frame(&io) && collision_glyph_mapper_frame(&rh->bus,true,0xd8u));
    ram[0x1e4]^=1u;
    assert(!live_jp_far_host_frame(&io) && !collision_glyph_mapper_frame(&rh->bus,true,0xd8u));
    ram[0x1e4]^=1u;
    unsigned n=0;
    while(rh->cpu.pc!=0xda2cu && n++<100u) {
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100u && rh->cpu.sp==0xcdu && rh->bus.mpr[6]==0x6du &&
           route->startup_ground_glyph_target_active);
    n=0;
    while(rh->cpu.pc!=0xb920u && n++<30u) {
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<30u && !route->startup_ground_glyph_target_active);
    uint8_t anchor=0;
    assert(theron_v1_selected_bitmap_glyph_frame(&rh->bus,true,&anchor) && anchor==0xcau);
    ram[0x1d3]^=1u;
    assert(!theron_v1_selected_bitmap_glyph_frame(&rh->bus,true,&anchor));
    ram[0x1d3]^=1u;
    route->startup_scene_game.scene_main_waiting=true;
    route->startup_scene_game.scene_main_resume_pc=0x5deeu;
    route->startup_scene_game.scene_main_resume_sp=0xd2u;
    n=0;
    while(rh->cpu.pc!=0x5deeu && n++<100000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100000u && rh->cpu.sp==0xd2u && rh->bus.mpr[6]==0x6cu &&
           !route->startup_live_jp_glyph_far && !route->startup_scene_active &&
           !route->startup_scene_game.scene_main_active &&
           !route->startup_scene_game.scene_main_waiting &&
           route->startup_phase==START_LIVE_JP_RETURN);
    /* A corrupted enclosing return must be rejected before the RTS. */
    route->remaining=0;
    ram[0x1d5]^=1u;
    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_BOUNDARY);
    route->boundary=false; /* Resume the controlled fixture after rejection. */
    route->remaining=0;
    ram[0x1d5]^=1u;
    ram[0x873]=0x5a; ram[0x9d]=0xff; ram[0x9e]=0xff;
    n=0;
    while(rh->cpu.pc!=0xa421u && n++<20u) {
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<20u && rh->cpu.sp==0xd4u && ram[0x9d]==0x5a &&
           ram[0x9e]==0 && rh->cpu.a==ram[7] && route->startup_phase==START_IDLE);
    assert(collision_glyph_direct_frame(&rh->bus,true,0xd4u));
    ram[0x1d5]^=1u;
    assert(!collision_glyph_direct_frame(&rh->bus,true,0xd4u));
    ram[0x1d5]^=1u;
    n=0;
    while(rh->cpu.pc!=0xa12fu && n++<10000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<10000u && rh->cpu.sp==0xd6u && rh->bus.mpr[6]==0x6cu);
    assert(gr_nested_glyph_frame(&rh->bus,true,0xdbu));
    ram[3]^=1u;
    assert(!gr_nested_glyph_frame(&rh->bus,true,0xdbu));
    ram[3]^=1u;
    ram[0x1e4]^=1u;
    assert(!gr_nested_glyph_frame(&rh->bus,true,0xdbu));
    ram[0x1e4]^=1u;
    n=0;
    while(rh->cpu.pc!=0xa144u && n++<100u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100u && rh->cpu.sp==0xd8u && ram[0xa1]==7 && ram[0xa2]==0xfe);
    n=0;
    while(rh->cpu.pc!=0xa190u && rh->cpu.pc!=0xa2b6u && n++<100u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100u && rh->cpu.pc==0xa2b6u && rh->cpu.sp==0xd8u);
    n=0;
    while(rh->cpu.pc!=0xa357u && n++<10000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<10000u && rh->cpu.sp==0xd6u);
    n=0;
    while(rh->cpu.pc!=0xa2feu && n++<10000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<10000u && rh->cpu.sp==0xd8u);
    n=0;
    while(rh->cpu.pc!=0xa4abu && n++<100000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100000u && rh->cpu.sp==0xdau && rh->bus.mpr[6]==0x6cu);
    assert(gr_jp_post_glyph_frame(&rh->bus,0xdbu));
    ram[3]^=1u;
    assert(!gr_jp_post_glyph_frame(&rh->bus,0xdbu));
    ram[3]^=1u;
    n=0;
    while(rh->cpu.pc!=0xa4bbu && n++<100u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100u && rh->cpu.sp==0xd8u);
    n=0;
    while(rh->cpu.pc!=0xa4adu && n++<100000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100000u && rh->cpu.sp==0xdau);
    n=0;
    while(rh->cpu.pc!=0x5e55u && n++<100000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100000u && rh->cpu.sp==0xddu);
    /* The fixture begins inside the glyph far call. Seed the live
     * wrapper saves from the corresponding bus state. */
    ram[0x1de]=ram[0x9f];
    assert(theron_v1_scene_cold_bus_read(&rh->bus,0x2873,&ram[0x1df]));
    ram[0x1e0]=rh->bus.mpr[4]; ram[0x1e1]=0x70u;
    assert(gr_jp_selected_return_outer(&rh->bus) && gr_jp_selected_return_pointer(&rh->bus));
    uint8_t expected[24];
    for(unsigned i=0;i<sizeof expected;i++)
        assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0x2f2cu+i),&expected[i]));
    n=0;
    while(((rh->cpu.pc>=0x5e55u && rh->cpu.pc<=0x5e6cu) ||
           (rh->cpu.pc>=0x59a3u && rh->cpu.pc<=0x59b6u)) && n++<100u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock));
            continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100u && rh->cpu.pc==0xd1efu && rh->cpu.sp==0xe3u &&
           rh->bus.mpr[5]==0x70u);
    for(unsigned i=0;i<sizeof expected;i++) {
        uint8_t v;
        assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0x208eu+i),&v));
        assert(v==expected[i]);
    }
    /* The fixture begins inside the far call. Supply the saved-context
     * length at the index used by the authentic reverse gateway. */
    ram[0x2ffu]=7u;
    /* The enclosing far call saved a second seven-byte context.
     * Restoring the inner one moves $D6 from $00 to $F8. */
    ram[0x3f7u]=7u;
    /* Continue the actual selected return through the reverse gateway. */
    n=0;
    while(rh->cpu.pc!=0xd15du && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && rh->cpu.sp==0xe7u && rh->bus.mpr[6]==0x6cu);
    assert(gr_jp_selected_post_reverse_frame(&rh->bus));
    ram[0x1e8]^=1u;
    assert(!gr_jp_selected_post_reverse_frame(&rh->bus));
    ram[0x1e8]^=1u;
    /* The restored caller sets up the first divide, preserving the
     * enclosing selected frame and the real JSR return. */
    n=0;
    while(rh->cpu.pc!=0x5a74u && n++<32u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<32u && rh->cpu.sp==0xe5u &&
           gr_word(&rh->bus,0x21e6u,0xd16au) &&
           gr_jp_selected_post_reverse_divide(&rh->bus,&rh->cpu));
    ram[0x1e6]^=1u;
    assert(!gr_jp_selected_post_reverse_divide(&rh->bus,&rh->cpu));
    ram[0x1e6]^=1u;
    /* Execute both source-owned divisions and the two local coordinate
     * setup calls, stopping before the next glyph call. */
    n=0;
    while(rh->cpu.pc!=0x4622u && n++<50000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected setup pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<50000u && rh->cpu.sp==0xebu && rh->bus.mpr[6]==0x6cu);
    /* Restore the enclosing selected gateway and execute its actual caller.
     * The saved context lengths above are supplied by this mid-call fixture. */
    n=0;
    while(rh->cpu.pc!=0xdb31u && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected reverse pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && rh->cpu.sp==0xeeu && rh->bus.mpr[6]==0x6au &&
           route->startup_low_jp_resume && gr_low_jp_return_outer(&rh->bus));
    /* The empty-slot branch unwinds three real reverse gateways. The
     * fixture starts inside a call, so supply the saved-context lengths
     * that the earlier forward gateways would have written. */
    uint8_t context_index=ram[0xd6];
    for(unsigned j=0;j<3u;j++)
        ram[(uint16_t)(0x2ffu+context_index-8u*j)]=7u;
    unsigned reverses=0;
    n=0;
    while(rh->cpu.pc!=0x4205u && n++<1000u) {
        if(rh->cpu.pc==0x4578u) {
            assert(reverses<3u && rh->cpu.sp==(uint8_t)(0xf0u+4u*reverses));
            unsigned cycles=0;
            uint16_t slot=(uint16_t)(0x2100u+(uint8_t)(rh->cpu.sp+1u));
            uint8_t saved=ram[slot-0x2000u];
            ram[slot-0x2000u]^=1u;
            assert(!theron_v1_native_game_command_reference_restore_step(
                &rh->bus,&rh->cpu,true,&cycles));
            ram[slot-0x2000u]=saved;
            ++reverses;
        }
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected unwind pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && reverses==3u && rh->cpu.sp==0xfdu && rh->bus.mpr[6]==0x69u);
    /* The restored startup caller clears $2EFB and BSRs into the
     * source-owned scene prefix. Exercise the public bridge handoff and
     * its first TII with the original selected frame still on the stack. */
    assert(theron_v1_startup_after_bat_read(raw,len,md5,&route->startup_after_source));
    route->stage.stage2.bound=true;
    assert(theron_v1_native_game_timed_bind(&route->game,&route->stage.stage2,
        sample_irq,route,rh->cpu.p));
    assert(theron_v1_native_scene_main_read(raw,len,md5,&route->game.scene_main_source));
    route->game.scene_main_enabled=true;
    assert(theron_v1_native_main_init_read(raw,len,md5,&route->game.scene_init_source));
    route->game.scene_init_enabled=true;
    assert(theron_v1_native_scene_tile_gate_read(raw,len,md5,&route->game.scene_gate));
    assert(theron_v1_native_scene_tile_lookup_read(raw,len,md5,&route->game.scene_lookup));
    route->game.scene_chain_enabled=true;
    assert(theron_v1_native_game_direction_source(raw,len,md5,&route->game.direction_source));
    assert(route->game.direction_source.jp);
    assert(theron_v1_native_scene_tile_helper_read(raw,len,md5,&route->game.scene_tile_helper));
    route->game.scene_subcalls_enabled=true;
    uint8_t xy[2]={ram[0x40],ram[0x41]};
    ram[0xefb]=0xffu;
    n=0;
    while(rh->cpu.pc!=0x5d7bu && n++<20u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected scene pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<20u && route->startup_scene_active && ram[0xefb]==0 &&
        rh->cpu.sp==0xfbu && ram[0x45]==xy[0] && ram[0x46]==xy[1] &&
        gr_word(&rh->bus,0x21fcu,0x4209u) && gr_word(&rh->bus,0x21feu,0x403fu));
    /* $5D7B writes the display state and calls the inline far gateway.
     * Let the real gateway and initializer execute through its first
     * banked child call. */
    n=0;
    while(rh->cpu.pc!=0xc141u && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected init pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && route->startup_scene_active &&
        route->startup_scene_game.scene_init_active && rh->bus.mpr[6]==0x6eu &&
        ram[0x36]==0xffu && ram[0x37]==0xffu);
    /* Follow the bank-$6E $C141 initializer and its inline copier.
     * With the fixture's live slot bits, BBR3 branches to $C1DF.
     * The BSR and enclosing far frames must remain on the stack. */
    n=0;
    while(rh->cpu.pc!=0xc1dfu && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected nested init pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && route->startup_scene_game.scene_init_active &&
        rh->cpu.sp==0xf2u && rh->bus.mpr[6]==0x6eu &&
        gr_word(&rh->bus,0x21f3u,0xc14du) &&
        gr_word(&rh->bus,0x21f5u,0x4577u) &&
        gr_word(&rh->bus,0x21f7u,0x4621u));
    /* Bank $6E has a different $C1DF from the bank-$69 far gateway.
     * Exercise the position-copy branch using the authentic instructions
     * and deliberately different destination bytes. */
    ram[0xba]=0xffu; ram[0xbb]=0xffu; ram[0xdb]=1u; ram[0xad]=0u;
    n=0;
    while(rh->cpu.pc!=0xc1fcu && n++<32u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<32u && rh->cpu.sp==0xf2u);
    uint8_t src0=ram[0xb4],src1=ram[0xb5],a=rh->cpu.a,x=rh->cpu.x,
        y=rh->cpu.y,p=rh->cpu.p,sp=rh->cpu.sp;
    uint8_t before=ram[0x3f],after=ram[0x42];
    ram[0x40]=(uint8_t)~src0; ram[0x41]=(uint8_t)~src1;
    n=0;
    while(rh->cpu.pc!=0xc203u && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && ram[0x40]==src0 && ram[0x41]==src1 &&
        ram[0x3f]==before && ram[0x42]==after && rh->cpu.a==a &&
        rh->cpu.x==x && rh->cpu.y==y && rh->cpu.p==p && rh->cpu.sp==sp);
    /* The alternate mode dispatch calls the index helper before
     * returning to $C231. Exercise its real BSR and nested JSR frame. */
    TheronV1NativeBootBridge *saved=malloc(sizeof *saved); assert(saved);
    *saved=*route;
    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
    ram[0xad]=0x0eu;
    n=0;
    while(rh->cpu.pc!=0x5142u && n++<1000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected index pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && route->startup_scene_game.scene_init_subphase==5u &&
        !route->startup_scene_game.scene_main_waiting && rh->cpu.sp==0xe8u && gr_word(&rh->bus,0x21e9u,0x51c9u) &&
        gr_word(&rh->bus,0x21edu,0x5330u) &&
        gr_word(&rh->bus,0x21efu,0x5333u) && gr_word(&rh->bus,0x21f1u,0xc230u));
    /* The builder returns to the index reader, which restores A/X,
     * reads the selected byte and unwinds the original BSR and JSR. */
    n=0;
    while(rh->cpu.pc!=0x5d91u && n++<100000u) {
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected index builder pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<100000u && rh->cpu.sp==0xeeu && rh->bus.mpr[2]==0x68u &&
        rh->bus.mpr[6]==0x6eu && !route->startup_scene_game.scene_main_waiting &&
        gr_word(&rh->bus,0x21efu,0x5337u) && gr_word(&rh->bus,0x21f1u,0xc230u));
    /* Restore the saved bank after the pointer body, then unwind the
     * visibility bridge and the index caller. */
    n=0;
    bool saw_pointer=false,saw_mapper=false,saw_restore=false;
    while(rh->cpu.pc!=0xc231u && n++<1000u) {
        if(rh->cpu.pc==0xc9c5u) {
            saw_pointer=true;
            unsigned cycles=0;
            assert(route->startup_scene_game.scene_init_subphase==14u);
            ram[0x100u+(uint8_t)(rh->cpu.sp+4u)]^=1u;
            assert(!theron_v1_native_main_visibility_step(
                &route->startup_scene_game.scene_init_source,&rh->bus,&rh->cpu,&cycles));
            ram[0x100u+(uint8_t)(rh->cpu.sp+4u)]^=1u;
        }
        if(rh->cpu.pc==0x44e7u) saw_mapper=true;
        if(rh->cpu.pc==0x4622u) saw_restore=true;
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP visibility return pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && saw_pointer && saw_mapper && saw_restore &&
        rh->cpu.sp==0xf2u && rh->bus.mpr[6]==0x6eu &&
        !route->startup_scene_game.scene_main_waiting);
    n=0;
    bool saw_select=false,saw_copy=false,saw_copy_return=false;
    bool saw_store=false,saw_facing=false,saw_facing_return=false;
    while(!(route->startup_scene_game.scene_phase==74u && rh->cpu.pc==0xc4a3u) && n++<1000u) {
        if(rh->cpu.pc==0xc48eu) saw_store=true;
        if(rh->cpu.pc==0x5104u) saw_facing=true;
        if(rh->cpu.pc==0xc4a0u) saw_facing_return=true;
        if(rh->cpu.pc==0xc446u) saw_select=true;
        if(rh->cpu.pc==0xc14fu) saw_copy=true;
        if(rh->cpu.pc==0xc157u) saw_copy_return=true;
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP visibility continuation pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && saw_select && saw_copy && saw_copy_return &&
        saw_store && saw_facing && saw_facing_return && rh->cpu.pc==0xc4a3u &&
        rh->cpu.sp==0xf2u && !route->startup_scene_game.scene_tii.active);
    /* Follow the actual empty-slot branch into the scene slot check and
     * its second clocked copy, preserving the outer scene frame. */
    n=0;
    bool saw_slot=false,saw_second_copy=false,saw_second_return=false;
    while(rh->cpu.pc!=0xcaccu && n++<1000u) {
        if(rh->cpu.pc==0x45ddu && route->startup_scene_game.scene_phase==0u) {
            unsigned cycles=0;
            uint8_t old=ram[0x100u+(uint8_t)(rh->cpu.sp+3u)];
            ram[0x100u+(uint8_t)(rh->cpu.sp+3u)]^=1u;
            TheronV1NativePoseFar rejected={0};
            assert(!theron_v1_native_pose_far_begin(&rh->bus,&rh->cpu,true,&rejected));
            ram[0x100u+(uint8_t)(rh->cpu.sp+3u)]=old;
            (void)cycles;
        }
        if(rh->cpu.pc==0xc593u) saw_slot=true;
        if(!saw_second_copy && route->startup_scene_game.scene_phase==79u && rh->cpu.pc==0xc14fu) {
            saw_second_copy=true;
            assert(gr_word(&rh->bus,(uint16_t)(0x2100u|(uint8_t)(rh->cpu.sp+2u)),0xc595u));
        }
        if(rh->cpu.pc==0xc596u) saw_second_return=true;
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP scene slot pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && saw_slot && saw_second_copy && saw_second_return &&
        rh->cpu.pc==0xcaccu && rh->cpu.sp==0xebu && rh->bus.mpr[6]==0x6fu &&
        route->startup_scene_game.pose_far.phase==2u &&
        gr_word(&rh->bus,(uint16_t)(0x2100u|(uint8_t)(rh->cpu.sp+1u)),0x4621u));
    /* The selected far target calls the original reference entry. */
    assert(theron_v1_native_scene_reference_read(raw,len,md5,
        &route->startup_scene_game.scene_reference));
    route->startup_scene_game.scene_reference_enabled=true;
    route->startup_scene_game.scene_chain_enabled=true;
    uint8_t saved_code=rh->bus.storage.cd_ram[7u*8192u+0xaccu];
    rh->bus.storage.cd_ram[7u*8192u+0xaccu]^=1u;
    unsigned rejected_cycles=0;
    assert(!theron_v1_native_pose_target_step(&rh->bus,&rh->cpu,true,
        &route->startup_scene_game.pose_far,&rejected_cycles));
    rh->bus.storage.cd_ram[7u*8192u+0xaccu]=saved_code;
    route->remaining=0;
    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    assert(rh->cpu.pc==0x5034u && rh->cpu.sp==0xe9u &&
        route->startup_scene_game.scene_phase==36u &&
        gr_word(&rh->bus,0x21eau,0xcaceu));
    route->remaining=0;
    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    assert(rh->cpu.pc==0x503bu && rh->cpu.sp==0xe7u);
    assert(theron_v1_native_scene_tile_helper_read(raw,len,md5,
        &route->startup_scene_game.scene_tile_helper));
    assert(theron_v1_native_scene_tile_lookup_read(raw,len,md5,
        &route->startup_scene_game.scene_lookup));
    n=0;
    while(rh->cpu.pc!=0xcacfu && n++<5000u) {
        route->remaining=0;
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
        if(r==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP slot reference pc=%04x sp=%02x phase=%u step=%u result=%d\n",
            rh->cpu.pc,rh->cpu.sp,route->startup_scene_game.scene_phase,n,r);
        assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<5000u && rh->cpu.pc==0xcacfu && rh->cpu.sp==0xebu &&
        route->startup_scene_game.scene_phase==0u);
    /* The other branch calls $510C with the real enclosing far frame. */
    {
        uint8_t before[8192]; memcpy(before,ram,sizeof before);
        TheronV1ColdCpu c=rh->cpu;
        ram[0x36]=0u; ram[0x37]=0u;
        unsigned cycles=0;
        for(unsigned i=0;i<5u;i++)
            assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,
                &route->startup_scene_game.pose_far,&cycles));
        assert(c.pc==0x510cu && c.sp==0xe9u &&
            gr_word(&rh->bus,0x21eau,0xcaddu));
        memcpy(ram,before,sizeof before);
    }
    /* Seed one nonempty slot, then let the original builder return to
     * the loop and the reference select its next slot. */
    ram[0x36]=0u; ram[0x37]=0u;
    unsigned slotloop_iterations=0;
    bool slotloop_saw_type=false,slotloop_saw_pointer=false,slotloop_saw_builder=false,slotloop_slotloop_saw_builder_return=false;
    n=0;
    while(rh->cpu.pc!=0x4622u && n++<200000u) {
        if(rh->cpu.pc==0xcacfu) ++slotloop_iterations;
        if(rh->cpu.pc==0x510cu) slotloop_saw_type=true;
        if(rh->cpu.pc==0x5179u) slotloop_saw_pointer=true;
        if(rh->cpu.pc==0x5142u || rh->cpu.pc==0x5178u) {
            if(rh->cpu.pc==0x5142u) slotloop_saw_builder=true;
            else slotloop_slotloop_saw_builder_return=true;
            assert(rh->cpu.sp==0xe7u &&
                gr_word(&rh->bus,0x21e8u,0x5186u) &&
                gr_word(&rh->bus,0x21eau,0xcae4u) &&
                gr_word(&rh->bus,0x21ecu,0x4621u));
            /* Rejection must occur before the builder modifies its caller. */
            TheronV1NativeGameTimed shadow=route->startup_scene_game;
            uint8_t old=ram[0x1e9]; ram[0x1e9]^=1u;
            uint16_t vector=0;
            assert(theron_v1_native_game_timed_step(&shadow,
                THERON_CPU_CLOCK_HIGH,1000,&vector)==THERON_NATIVE_GAME_TIMED_FAILED);
            ram[0x1e9]=old;
        }
        route->remaining=0;
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
        if(r==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected slot pc=%04x sp=%02x phase=%u result=%d step=%u\n",
            rh->cpu.pc,rh->cpu.sp,route->startup_scene_game.scene_phase,r,n);
        assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<200000u && rh->cpu.pc==0x4622u && rh->cpu.sp==0xedu &&
        rh->bus.mpr[6]==0x6fu && slotloop_saw_type && slotloop_saw_pointer && slotloop_saw_builder &&
        slotloop_slotloop_saw_builder_return && slotloop_iterations>1u);
    /* The far restore lands in the stub, then the selected caller
     * branches on the restored flags. Its copy is clocked separately. */
    assert(route->startup_scene_game.scene_phase==0u &&
        route->startup_scene_game.pose_far.phase==2u);
    bool slotret_saw_stub=false,slotret_saw_branch=false,slotret_saw_copy=false,slotret_saw_resume=false;
    bool slotret_saw_next=false, saw_far=false, saw_child=false, saw_helper=false;
    bool saw_tii=false, saw_copy_result=false, saw_dispatch=false;
    uint8_t tii0=0,tii1=0;
    uint8_t copy0=ram[0xba],copy1=ram[0xbb];
    n=0;
    while((route->startup_scene_game.scene_phase ||
            route->startup_scene_game.pose_far.phase) && rh->cpu.pc!=0x53efu && rh->cpu.pc!=0xc27fu &&
            rh->cpu.pc!=0xc282u && n++<5000u) {
        if(rh->cpu.pc==0xc242u) {
            TheronV1ColdCpu c=rh->cpu;
            TheronV1NativePoseFar far=route->startup_scene_game.pose_far;
            unsigned cycles=0;
            uint8_t old=ram[0x1ea]; ram[0x1ea]^=1u;
            assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            ram[0x1ea]=old;
            /* The selected builder return owns $5104/$510C only under
             * its $C2A8 frame. The existing $C267 caller below shares $510C. */
            {
                uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
                const uint8_t frame[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1ea,frame,sizeof frame);
                ram[0x54]=0; ram[0x36]=1; ram[0x37]=4;
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0xc2a9,.sp=0xe9,.p=0x10,.a=4,.x=1,.y=4};
                unsigned count=0;
                while(q.pc!=0xc30bu && count++<100u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc30bu && q.sp==0xe9u && q.a==1u);
                ram[0x1ea]^=1u; q.pc=0xc2a9u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                memcpy(ram,saved,sizeof saved);
            }
            /* The selected empty pose copies $20A8 to $36/$37 before
             * the two source-qualified calls and the sentinel branch. */
            {
                uint8_t saved[8192], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1ea,frame,sizeof frame);
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0xc31a,.sp=0xe9,.p=0x10};
                ram[0xad]=0; ram[0x36]=0xfe; ram[0x37]=0xff;
                ram[0x1ea]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1ea]^=1u;
                unsigned count=0;
                while(q.pc!=0x5034 && count++<30u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0x5034 && q.sp==0xe7 && gr_word(&rh->bus,0x21e8,0xc331));
                q.pc=0xc31a; q.sp=0xe9; ram[0xad]=1; ram[0xbb]=1;
                ram[0xaf]=3; ram[0xae]=4; count=0;
                while(q.pc!=0x5dbb && count++<30u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0x5dbb && q.sp==0xe7 && q.x==3 && q.y==4 &&
                    gr_word(&rh->bus,0x21e8,0xc32a));
                q.pc=0xc332; q.sp=0xe9; ram[0x36]=0xfe; ram[0x37]=0xff; count=0;
                while(q.pc!=0xc4c0 && count++<30u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc4c0 && q.sp==0xe9);
                q.pc=0xc332; ram[0x36]=0; count=0;
                while(q.pc!=0xc341 && count++<30u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc341 && q.sp==0xe9);
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* The $C32F postcopy calls the same $5034 builder with
             * a $C331 return above the selected pose frame. */
            {
                uint8_t saved[8192], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x31,0xc3,0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1e8,frame,sizeof frame);
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0x5034,.sp=0xe7,.p=0};
                ram[0x1ef]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1ef]^=1u;
                assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles) &&
                    q.pc==0x503b && q.sp==0xe5);
                assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles) &&
                    q.pc==0x4fc2 && q.sp==0xe3);
                assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles) &&
                    q.pc==0x453a && q.sp==0xe1);
                q.pc=0x5036; q.sp=0xe7; q.x=0x12; q.y=0x34;
                for(unsigned j=0;j<3u;j++)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc332 && q.sp==0xe9 && ram[0x36]==0x12 && ram[0x37]==0x34);
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* $C341 dispatches through the type leaf and preserves the
             * selected pose frame through the $C4BA pointer call. */
            {
                uint8_t saved[8192], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1ea,frame,sizeof frame);
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0xc341,.sp=0xe9,.p=0};
                ram[0x1ea]^=1;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1ea]^=1;
                for(unsigned k=0;k<3u;k++) {
                    q.pc=0xc341; q.sp=0xe9; ram[0x37]=k==0?4:k==1?12:16; ram[0x36]=0xfe;
                    uint16_t stop=k==0?0xc332:k==1?0x5247:0xc4c0;
                    unsigned count=0;
                    while(q.pc!=stop && count++<40u) {
                        if(k==0 && q.pc==0x5179) ram[0x37]=0xff;
                        assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                    }
                    assert(q.pc==stop);
                }
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* The type-3 path calls $5247 with the selected $C34F
             * return. The nested $51C5 builder must retain that frame. */
            {
                uint8_t saved[8192], old_mpr3=rh->bus.mpr[3], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x4f,0xc3,0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1e8,frame,sizeof frame); ram[0]=0x68;
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0x5247,.sp=0xe7,.p=3,.a=3,.x=1,.y=1};
                ram[0x1ea]^=1;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1ea]^=1;
                unsigned count=0;
                while(q.pc!=0xc350 && count++<20000u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc350 && q.sp==0xe9);
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,old_mpr3));
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* $C355 dispatches from the second packed reader. Compare
             * both branches and every table entry with the JP source table. */
            {
                uint8_t saved[8192], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x54,0xc3,0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1e8,frame,sizeof frame);
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                for(unsigned b2=0;b2<16u;b2++) for(unsigned flag=0;flag<2u;flag++) {
                    ram[0xb2]=(uint8_t)b2; ram[0x54]=flag?0xff:0; ram[0xad]=0x82;
                    TheronV1ColdCpu q={.pc=0xc355,.sp=0xe9,.p=0x41,.a=0x91,.x=1,.y=4};
                    unsigned count=0;
                    while(q.pc>=0xc355 && q.pc<=0xc37b && count++<30u)
                        assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                    assert(ram[0xb5]==0x91 && ram[0xb4]==0x82);
                    if(!flag) assert(q.pc==0xc423);
                    else if(b2>=10u) assert(q.pc==0xc4ba);
                    else {
                        uint8_t lo,hi;
                        assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0xc37c+2*b2),&lo));
                        assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0xc37d+2*b2),&hi));
                        assert(q.pc==(uint16_t)(lo|((unsigned)hi<<8)));
                    }
                }
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* $C3AC tests the selected bounds and may set the low bit
             * of $B4 before continuing through $C421. */
            {
                uint8_t saved[8192], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t frame[]={0x54,0xc3,0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1e8,frame,sizeof frame);
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                for(unsigned bb=0;bb<2u;bb++) for(unsigned da=0;da<2u;da++)
                for(unsigned b5=0;b5<3u;b5++) for(unsigned ac=0;ac<2u;ac++)
                for(unsigned ad=0;ad<2u;ad++) for(unsigned x=0;x<2u;x++) {
                    ram[0xbb]=bb?0xff:0; ram[0xda]=da;
                    ram[0xb5]=b5==2?0xff:b5; ram[0xac]=ac; ram[0xad]=ad;
                    ram[0x3f]=x?0xff:3; ram[0xb4]=0xaa;
                    TheronV1ColdCpu q={.pc=0xc3ac,.sp=0xe9,.p=0x81,.a=0xc3,.x=0x0c,.y=6};
                    unsigned count=0;
                    while(q.pc!=0xc4ba && q.pc!=0xc477 && count++<40u)
                        assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                    bool draw=!bb || !da || (!b5 && ac);
                    assert(q.pc==(draw?0xc4ba:0xc477));
                    uint8_t expected=0xaa;
                    if(!draw && b5) expected=(ad && (uint8_t)(ram[0x3f]+1u)==ram[0xb5])?1:0;
                    assert(ram[0xb4]==expected);
                }
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* The selected $C477 bounds routine invokes three packed
             * readers with distinct return frames. */
            {
                uint8_t saved[8192], old_mpr3=rh->bus.mpr[3], old_mpr6=rh->bus.mpr[6];
                memcpy(saved,ram,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,0x6d));
                const uint8_t outer[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1ea,outer,sizeof outer); ram[0]=0x68;
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                ram[0x1e8]=0x54; ram[0x1e9]=0xc3;
                TheronV1ColdCpu q={.pc=0xc477,.sp=0xe9,.p=3,.a=0,.x=0x0c,.y=6};
                ram[0x1ea]^=1;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1ea]^=1;
                unsigned count=0;
                while(q.pc!=0xc4ba && q.pc!=0xc4a2 && q.pc!=0xc4af && count++<100000u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0xc4ba || q.pc==0xc4a2 || q.pc==0xc4af);
                for(unsigned mode=0;mode<3u;mode++) for(unsigned value=0;value<256u;value++) {
                    uint16_t ret=mode==0?0xc480:mode==1?0xc479:0xc499;
                    uint16_t bsr=mode==0?0x51b5:mode==1?0x51d2:0x51dd;
                    ram[0x1e6]=(uint8_t)bsr; ram[0x1e7]=(uint8_t)(bsr>>8);
                    ram[0x1e8]=(uint8_t)ret; ram[0x1e9]=(uint8_t)(ret>>8);
                    q=(TheronV1ColdCpu){.pc=mode==0?0x51b6:mode==1?0x51d3:0x51de,
                        .sp=0xe7,.p=0x41,.a=(uint8_t)value};
                    count=0;
                    while(q.pc!=(uint16_t)(ret+1u) && count++<8u)
                        assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                    unsigned expected=mode==0?((value&0x18u)>>3):mode==1?((value>>5)&1u):((value>>6)&1u);
                    assert(q.pc==(uint16_t)(ret+1u) && q.sp==0xe9 && q.a==expected);
                }
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,old_mpr3));
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,6,old_mpr6));
            }
            /* The $5142 builder keeps the selected pointer's $5186
             * return above the pose frame through the leaf and mapper. */
            {
                uint8_t saved[8192], old_mpr3=rh->bus.mpr[3];
                memcpy(saved,ram,sizeof saved);
                const uint8_t frame[]={0x86,0x51,0xec,0xc2,0x77,0x45,0x21,0x46,
                                       0x6e,0x4e,0x5d,0xe2,0xc5};
                memcpy(ram+0x1e6,frame,sizeof frame);
                ram[0]=0x68; ram[0x36]=1; ram[0x37]=4;
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                TheronV1ColdCpu q={.pc=0x5142u,.sp=0xe5u,.p=0x10u};
                ram[0x1e6]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1e6]^=1u;
                unsigned count=0;
                while(q.pc!=0x59b9u && count++<100u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0x59b9u && q.sp==0xe2u && rh->bus.mpr[3]==0x74u);
                /* The product uses the same source as the scene slot, with
                 * this pose reader's distinct outer return frame. */
                ram[0x1e6]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                ram[0x1e6]^=1u;
                count=0;
                while(q.pc!=0x5160u && count++<20000u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0x5160u && q.sp==0xe4u);
                count=0;
                while(q.pc!=0x5187u && count++<100u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                assert(q.pc==0x5187u && q.sp==0xe7u);
                memcpy(ram,saved,sizeof saved);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,old_mpr3));
            }
            /* $C2EA/$C30E share the pointer reader with the scene slot.
             * Keep the selected pose frame live through both exits. */
            {
                uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
                const uint8_t frame[]={0x77,0x45,0x21,0x46,0x6e,0x4e,0x5d,0xe2,0xc5};
                TheronV1NativePoseFar selected=far; selected.entry_sp=0xee;
                for(unsigned k=0;k<4u;k++) {
                    memcpy(ram+0x1ea,frame,sizeof frame);
                    ram[0x36]=k<2u?0xfeu:1u; ram[0x37]=k<2u?0xffu:4u;
                    TheronV1ColdCpu q={.pc=k&1u?0xc30eu:0xc2eau,.sp=0xe9u,.p=0x10u};
                    uint16_t stop=k<2u?(k&1u?0xc311u:0xc2edu):0x5142u;
                    unsigned count=0;
                    while(q.pc!=stop && count++<20u) {
                        uint16_t pc=q.pc;
                        assert(theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                        if(pc==0x5185u) assert(cycles==8u && q.pc==0x5142u);
                    }
                    assert(q.pc==stop && q.sp==(k<2u?0xe9u:0xe5u));
                    if(k>=2u) assert(gr_word(&rh->bus,0x21e6u,0x5186u));
                }
                memcpy(ram+0x1ea,frame,sizeof frame);
                ram[0x1e8]=0xec; ram[0x1e9]=0xc2;
                TheronV1ColdCpu q={.pc=0x5179u,.sp=0xe7u,.p=0x10u};
                ram[0x1e8]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&q,true,&selected,&cycles));
                memcpy(ram,saved,sizeof saved);
            }
            /* Both source branches retain the same real far frame. */
            uint8_t before[8192]; memcpy(before,ram,sizeof before);
            c.pc=0xc267u;
            assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles) &&
                c.pc==0x510cu && c.sp==0xe7u && cycles==7u);
            for(unsigned k=0;k<5u;k++)
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            assert(c.pc==0xc26au && c.sp==0xe9u &&
                c.a==((ram[0x37]&0x3cu)>>2u));
            assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles) &&
                c.pc==0x5bc6u && c.sp==0xe7u &&
                gr_word(&rh->bus,0x21e8u,0xc26eu));
            uint8_t nested[8192]; memcpy(nested,ram,sizeof nested);
            for(unsigned k=0;k<3u;k++) {
                TheronV1ColdCpu d=c;
                ram[0x36]=k==2u?0x12u:0xffu;
                ram[0x37]=k==0u?0xffu:0x12u;
                unsigned count=0;
                while(d.pc!=0x53efu && d.pc!=0xc26fu && count++<8u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&d,true,&far,&cycles));
                if(k==0u) assert(d.pc==0xc26fu && d.sp==0xe9u && d.a==0xffu);
                else assert(d.pc==0x53efu && d.sp==0xe5u &&
                    gr_word(&rh->bus,0x21e6u,0x5bd4u));
                memcpy(ram,nested,sizeof nested);
            }
            /* A nonempty type-9 slot reaches the product under the
             * selected slot frame, rather than the ordinary pose frame. */
            {
                TheronV1ColdCpu d=c;
                uint8_t mpr3=rh->bus.mpr[3];
                ram[0x36]=0x12u; ram[0x37]=0x24u;
                unsigned count=0;
                while(d.pc!=0x59b9u && count++<200u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&d,true,&far,&cycles));
                assert(count<200u && d.sp==0xdau &&
                    gr_word(&rh->bus,0x21dbu,0x515fu));
                count=0;
                while(d.pc!=0x5160u && count++<20000u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&d,true,&far,&cycles));
                assert(count<20000u && d.sp==0xdcu);
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,mpr3));
            }
            memcpy(ram,before,sizeof before);
            for(unsigned k=0;k<3u;k++) {
                c=rh->cpu; c.pc=0xc271u;
                ram[0xad]=k==0u?1u:0u; ram[0xbb]=k==1u?0xffu:0u;
                unsigned steps=0;
                while(c.pc!=0xc27fu && c.pc!=0xc282u && steps++<8u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==(k==2u?0xc27fu:0xc282u));
                memcpy(ram,before,sizeof before);
            }
        }
        if(rh->cpu.pc==0x5bc6u || rh->cpu.pc==0xc27fu || rh->cpu.pc==0xc282u)
            saw_dispatch=true;
        if(rh->cpu.pc==0xc246u && !route->startup_scene_game.scene_tii.active) {
            saw_tii=true; tii0=ram[0x36]; tii1=ram[0x37];
        }
        if(rh->cpu.pc==0xc24du) {
            assert(ram[0xa8]==tii0 && ram[0xa9]==tii1);
            saw_copy_result=true;
        }
        if(rh->cpu.pc==0xc25bu) {
            uint8_t orig0=ram[0x36],orig1=ram[0x37];
            for(unsigned k=0;k<3u;k++) {
                TheronV1ColdCpu c=rh->cpu;
                TheronV1NativePoseFar far=route->startup_scene_game.pose_far;
                unsigned cycles=0;
                ram[0x36]=k==2u?0x12u:0xffu;
                ram[0x37]=k==0u?0xffu:0x12u;
                unsigned steps=0;
                while(c.pc!=0xc267u && c.pc!=0xc271u && steps++<8u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==(k==0u?0xc271u:0xc267u));
            }
            ram[0x36]=orig0; ram[0x37]=orig1;
        }
        if(rh->cpu.pc==0x45ddu) saw_far=true;
        if(rh->cpu.pc==0xc23eu) saw_child=true;
        if(rh->cpu.pc==0x453au) saw_helper=true;
        if(rh->cpu.pc==0x5d61u) {
            slotret_saw_stub=true;
            TheronV1ColdCpu c=rh->cpu;
            unsigned cycles=0;
            uint8_t old=ram[0x1f1]; ram[0x1f1]^=1u;
            assert(!theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles));
            ram[0x1f1]=old;
            /* The other branch prepares the next inline far call. */
            assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                c.pc==0xc5b5u && c.sp==0xf2u && cycles==7u);
            c.p &= (uint8_t)~2u;
            assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                c.pc==0xc5b7u && cycles==2u);
            for(unsigned k=0;k<3u;k++)
                assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles));
            assert(c.pc==0xc5bdu && c.a==1u && c.x==ram[0x40] && c.y==ram[0x41]);
        }
        if(rh->cpu.pc==0xc5b5u) slotret_saw_branch=true;
        if(rh->cpu.pc==0xc14fu) { slotret_saw_copy=true; copy0=ram[0xba]; copy1=ram[0xbb]; }
        if(rh->cpu.pc==0xc5ceu) slotret_saw_resume=true;
        if(rh->cpu.pc==0xc5d2u) {
            /* Exercise both original comparison branches with a CPU
             * copy and restore the live RAM after each path. */
            uint8_t before[8192]; memcpy(before,ram,sizeof before);
            for(unsigned equal=0;equal<2u;equal++) {
                TheronV1ColdCpu c=rh->cpu; unsigned cycles=0;
                c.p=(uint8_t)((c.p&~2u)|(equal?2u:0u));
                assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles));
                if(equal) {
                    assert(c.pc==0xc5d4u);
                    for(unsigned k=0;k<7u;k++)
                        assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles));
                    assert(c.pc==0xc160u && c.sp==0xf0u &&
                        gr_word(&rh->bus,0x21f1u,0xc5e2u));
                    assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                        c.pc==0xc14eu && c.sp==0xeeu && cycles==8u &&
                        gr_word(&rh->bus,0x21efu,0xc161u));
                } else {
                    assert(c.pc==0xc5e5u);
                    assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                        c.pc==0xc734u && c.sp==0xf0u &&
                        gr_word(&rh->bus,0x21f1u,0xc5e7u));
                    assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                        c.pc==0xc736u);
                    assert(theron_v1_native_game_command_step(&rh->bus,&c,true,&cycles) &&
                        c.pc==0x4f6eu);
                }
                memcpy(ram,before,sizeof before);
            }
            slotret_saw_next=true;
        }
        route->remaining=0;
        TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
        if(r==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP post slot pc=%04x sp=%02x phase=%u result=%d\n",
            rh->cpu.pc,rh->cpu.sp,route->startup_scene_game.scene_phase,r);
        assert(r==THERON_BOOT_BRIDGE_STEP);
    }
    saw_dispatch= rh->cpu.pc==0x53efu || rh->cpu.pc==0xc27fu || rh->cpu.pc==0xc282u;
    assert(n<5000u && slotret_saw_stub && slotret_saw_branch && slotret_saw_copy && slotret_saw_resume &&
        slotret_saw_next && ram[0x36]==copy0 && ram[0x37]==copy1 && (
        (rh->cpu.pc==0x4f6eu && rh->cpu.sp==0xf0u) ||
        (saw_far && saw_child && saw_helper && saw_tii && saw_copy_result && saw_dispatch &&
         rh->bus.mpr[6]==0x6du &&
         ((rh->cpu.pc==0x53efu && rh->cpu.sp==0xe5u &&
           gr_word(&rh->bus,0x21e6u,0x5bd4u) &&
           gr_word(&rh->bus,0x21e8u,0xc26eu)) ||
          ((rh->cpu.pc==0xc27fu || rh->cpu.pc==0xc282u) && rh->cpu.sp==0xe9u)) &&
         gr_word(&rh->bus,0x21eau,0x4577u) &&
         gr_word(&rh->bus,0x21ecu,0x4621u) &&
         gr_word(&rh->bus,0x21efu,0x5d4eu) &&
         gr_word(&rh->bus,0x21f1u,0xc5e2u))));
    if (rh->cpu.pc==0x53efu) {
        /* Exercise every original type dispatch with the actual slot frame.
         * The table readers are separate owners. */
        uint8_t nested[8192]; memcpy(nested,ram,sizeof nested);
        TheronV1ColdCpu initial=rh->cpu;
        for(unsigned type=0;type<16u;type++) {
            TheronV1ColdCpu c=initial;
            TheronV1NativePoseFar far=route->startup_scene_game.pose_far;
            unsigned cycles=0,steps=0;
            ram[0x37]=(uint8_t)(type<<2);
            uint8_t byte=rh->bus.storage.cd_ram[0x13efu];
            rh->bus.storage.cd_ram[0x13efu]^=1u;
            assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            rh->bus.storage.cd_ram[0x13efu]=byte;
            while(c.pc!=0x5bd5u && c.pc!=0x5259u && c.pc!=0x5262u &&
                  c.pc!=0x526au && steps++<32u)
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            assert(steps<32u);
            if(type==7u) assert(c.pc==0x5bd5u && c.sp==0xe7u && c.a==0u);
            else if(type==5u || type==6u || type==8u || type==9u || type==10u)
                assert(c.pc==(type==8u?0x526au:type==9u?0x5259u:0x5262u) &&
                    c.sp==0xe3u);
            else assert(c.pc==0x5bd5u && c.sp==0xe7u && c.a==0xffu);
            if(type==5u || type==6u || type==8u || type==9u || type==10u) {
                uint16_t base=c.pc;
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==base+2u && c.a==(type==9u?4u:type==8u?3u:2u));
                ram[0x1e4]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                ram[0x1e4]^=1u;
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==0x51c5u && c.sp==0xe1u &&
                    gr_word(&rh->bus,0x21e2u,base+4u));
            }
            memcpy(ram,nested,sizeof nested);
        }
        ram[0x37]=0x24u;
        n=0;
        while(rh->cpu.pc!=0x51c5u && n++<32u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r==THERON_BOOT_BRIDGE_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
            }
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<32u && rh->cpu.sp==0xe1u &&
            gr_word(&rh->bus,0x21e2u,0x525bu) &&
            gr_word(&rh->bus,0x21e4u,0x5400u));
    }
    if (rh->cpu.pc==0x53efu) {
        /* Exercise every original type dispatch with the actual slot frame.
         * The table readers are separate owners. */
        uint8_t nested[8192]; memcpy(nested,ram,sizeof nested);
        TheronV1ColdCpu initial=rh->cpu;
        for(unsigned type=0;type<16u;type++) {
            TheronV1ColdCpu c=initial;
            TheronV1NativePoseFar far=route->startup_scene_game.pose_far;
            unsigned cycles=0,steps=0;
            ram[0x37]=(uint8_t)(type<<2);
            uint8_t byte=rh->bus.storage.cd_ram[0x13efu];
            rh->bus.storage.cd_ram[0x13efu]^=1u;
            assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            rh->bus.storage.cd_ram[0x13efu]=byte;
            while(c.pc!=0x5bd5u && c.pc!=0x5259u && c.pc!=0x5262u &&
                  c.pc!=0x526au && steps++<32u)
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
            assert(steps<32u);
            if(type==7u) assert(c.pc==0x5bd5u && c.sp==0xe7u && c.a==0u);
            else if(type==5u || type==6u || type==8u || type==9u || type==10u)
                assert(c.pc==(type==8u?0x526au:type==9u?0x5259u:0x5262u) &&
                    c.sp==0xe3u);
            else assert(c.pc==0x5bd5u && c.sp==0xe7u && c.a==0xffu);
            if(type==5u || type==6u || type==8u || type==9u || type==10u) {
                uint16_t base=c.pc;
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==base+2u && c.a==(type==9u?4u:type==8u?3u:2u));
                ram[0x1e4]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                ram[0x1e4]^=1u;
                assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==0x51c5u && c.sp==0xe1u &&
                    gr_word(&rh->bus,0x21e2u,base+4u));
                uint8_t a=c.a,x=c.x;
                ram[0x1e2]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                ram[0x1e2]^=1u;
                rh->bus.storage.cd_ram[0x11c5]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                rh->bus.storage.cd_ram[0x11c5]^=1u;
                for(unsigned j=0;j<3u;j++)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(c.pc==0x5142u && c.sp==0xddu &&
                    gr_word(&rh->bus,0x21deu,0x51c9u) &&
                    ram[0x1e0u]==x && ram[0x1e1u]==a);
                uint8_t old_mpr3=rh->bus.mpr[3];
                unsigned steps=0;
                while(c.pc!=0x59b9u && steps++<40u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(steps<40u && c.sp==0xdau &&
                    gr_word(&rh->bus,0x21dbu,0x515fu) &&
                    gr_word(&rh->bus,0x21deu,0x51c9u) &&
                    ram[0x14]==ram[0x36] && ram[0x15]==(ram[0x37]&3u) &&
                    rh->bus.mpr[3]==(uint8_t)(ram[0]+0x0cu));
                assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,3,old_mpr3));
                uint8_t op=rh->bus.storage.cd_ram[0x19b9u];
                rh->bus.storage.cd_ram[0x19b9u]^=1u;
                assert(!theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                rh->bus.storage.cd_ram[0x19b9u]=op;
                steps=0;
                while(c.pc!=0x5160u && steps++<20000u)
                    assert(theron_v1_native_pose_target_step(&rh->bus,&c,true,&far,&cycles));
                assert(steps<20000u && c.sp==0xdcu &&
                    gr_word(&rh->bus,0x21deu,0x51c9u));
            }
            memcpy(ram,nested,sizeof nested);
        }
        ram[0x37]=0x24u;
        n=0;
        while(rh->cpu.pc!=0x51c5u && n++<32u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r==THERON_BOOT_BRIDGE_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
            }
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<32u && rh->cpu.sp==0xe1u &&
            gr_word(&rh->bus,0x21e2u,0x525bu) &&
            gr_word(&rh->bus,0x21e4u,0x5400u));
        n=0;
        while(rh->cpu.pc!=0x5142u && n++<4u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r==THERON_BOOT_BRIDGE_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
            }
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<4u && rh->cpu.sp==0xddu &&
            gr_word(&rh->bus,0x21deu,0x51c9u));
        n=0;
        while(rh->cpu.pc!=0x59b9u && n++<40u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r==THERON_BOOT_BRIDGE_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
            }
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<40u && rh->cpu.sp==0xdau &&
            gr_word(&rh->bus,0x21dbu,0x515fu) &&
            gr_word(&rh->bus,0x21deu,0x51c9u));
        n=0;
        while(rh->cpu.pc!=0x5160u && n++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r==THERON_BOOT_BRIDGE_FRAME) {
                assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
            }
            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "JP packed product pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<20000u && rh->cpu.sp==0xdcu &&
            gr_word(&rh->bus,0x21deu,0x51c9u));
    }
    *route=*saved; memcpy(ram,saved_ram,sizeof saved_ram); free(saved);
    /* The ordinary mode enters the bounds gate and the source lookup.
     * Its returned tile determines the next caller branch. */
    ram[0xb4]=1u; ram[0xb5]=2u; ram[0x2d]=0x40u; ram[0x2e]=0x40u;
    bool saw_gate=false,saw_lookup=false;
    n=0;
    while(!route->startup_scene_game.scene_main_waiting &&
          !(route->startup_scene_game.scene_phase==74u && rh->cpu.pc==0xc4a3u) &&
          n++<1000u) {
        if(rh->cpu.pc==0x50f1u) saw_gate=true;
        if(rh->cpu.pc==0x50c7u) saw_lookup=true;
        route->remaining=0;
        TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
        if(result==THERON_BOOT_BRIDGE_FRAME) {
            assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
        }
        if(result!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
            "JP selected gate pc=%04x sp=%02x step=%u\n",rh->cpu.pc,rh->cpu.sp,n);
        assert(result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(n<1000u && saw_gate && saw_lookup && rh->cpu.sp==0xf2u &&
        (rh->cpu.pc==0xc258u || rh->cpu.pc==0xc4a3u || rh->cpu.pc==0xc48eu || rh->cpu.pc==0xc44cu ||
         rh->cpu.pc==0xc347u || rh->cpu.pc==0xc3e7u));
    memcpy(ram,original,sizeof original); free(vdc); free(route);
}

/* The second US clip call replaces the first call's return word. Execute
 * authentic source bytes and verify both the frame and the actual RTS. */
static void check_us_second_clip(const uint8_t *raw,size_t len,const char *md5,
    const TheronV1SceneColdMappedBus *original)
{
    TheronV1NativeSceneClipFinishSource source;
    assert(theron_v1_native_scene_clip_finish_read(raw,len,md5,&source));
    assert(source.continuation[0x0f]==0x20 &&
        source.continuation[0x10]==0xeb && source.continuation[0x11]==0xc2);
    assert(source.clip[0xc2ebu-0xc2d2u]==0x18);
    uint8_t ram[8192]={0};
    TheronV1SceneColdMappedBus bus=*original;
    bus.storage.main_ram=ram;
    bus.mpr[3]=0x71; bus.mpr[4]=0x72; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
    ram[0x1df]=0x09; ram[0x1e0]=0xc4;
    ram[0x1e1]=0xe4; ram[0x1e2]=0xc1;
    ram[1]=0x35; ram[2]=0x4b; ram[3]=0xe2; ram[4]=0xc1;
    TheronV1ColdCpu cpu={.pc=0xc2eb,.sp=0xde,.p=0xc0,.a=0x97,.x=0,.y=6};
    assert(theron_v1_startup_low_us_4b33_finish_second_clip_frame(&bus,&cpu));
    ram[0x1df]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_second_clip_frame(&bus,&cpu));
    ram[0x1df]^=1; ram[0x1e1]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_second_clip_frame(&bus,&cpu));
    ram[0x1e1]^=1; cpu.sp--;
    assert(!theron_v1_startup_low_us_4b33_finish_second_clip_frame(&bus,&cpu));
    cpu.sp++;
    unsigned steps=0,cycles=0;
    while(cpu.pc!=0xc40a && steps++<2000) {
        assert(theron_v1_native_scene_clip_finish_step(&source,&bus,&cpu,&cycles)==
            THERON_NATIVE_CLIP_FINISH_STEP && cycles);
    }
    assert(steps<2000 && cpu.pc==0xc40a && cpu.sp==0xe0);
    /* $C423 calls the nested $C321 entry after the second clip returns. */
    assert(source.continuation[0x2b]==0x20 &&
        source.continuation[0x2c]==0x21 && source.continuation[0x2d]==0xc3);
    assert(source.clip[0xc321u-0xc2d2u]==0xad);
    /* A zero-size clip can discard the nested return and reject directly
     * to $C1E5. Supply bounds that take the normal RTS path here. */
    memset(ram,0,sizeof ram);
    ram[0x71f]=10; ram[0x92]=5; ram[0x71b]=20; ram[0x71d]=20;
    ram[0x71e]=200; ram[0x720]=20; ram[0x721]=200;
    ram[0x1df]=0x25; ram[0x1e0]=0xc4;
    ram[0x1e1]=0xe4; ram[0x1e2]=0xc1;
    ram[1]=0x35; ram[2]=0x4b; ram[3]=0xe2; ram[4]=0xc1;
    cpu=(TheronV1ColdCpu){.pc=0xc321,.sp=0xde,.p=0x80,.x=0x40,.y=6};
    assert(theron_v1_startup_low_us_4b33_finish_nested_clip_frame(&bus,&cpu));
    ram[0x1df]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_nested_clip_frame(&bus,&cpu));
    ram[0x1df]^=1; ram[0x1e1]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_nested_clip_frame(&bus,&cpu));
    ram[0x1e1]^=1;
    steps=0;
    while(cpu.pc!=0xc426 && steps++<2000) {
        assert(theron_v1_native_scene_clip_finish_step(&source,&bus,&cpu,&cycles)==
            THERON_NATIVE_CLIP_FINISH_STEP && cycles);
    }
    assert(steps<2000 && cpu.pc==0xc426 && cpu.sp==0xe0);
    /* $C4A5 calls $C364 and its RTS resumes at $C4A8. */
    assert(source.continuation[0xad]==0x20 &&
        source.continuation[0xae]==0x64 && source.continuation[0xaf]==0xc3);
    assert(source.clip[0xc364u-0xc2d2u]==0x84);
    memset(ram,0,sizeof ram);
    ram[0x1df]=0xa7; ram[0x1e0]=0xc4;
    ram[0x1e1]=0xe4; ram[0x1e2]=0xc1;
    ram[1]=0x35; ram[2]=0x4b; ram[3]=0xe2; ram[4]=0xc1;
    cpu=(TheronV1ColdCpu){.pc=0xc364,.sp=0xde,.p=0x80,.y=6};
    assert(theron_v1_startup_low_us_4b33_finish_final_clip_frame(&bus,&cpu));
    ram[0x1df]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_final_clip_frame(&bus,&cpu));
    ram[0x1df]^=1; ram[0x1e1]^=1;
    assert(!theron_v1_startup_low_us_4b33_finish_final_clip_frame(&bus,&cpu));
    ram[0x1e1]^=1;
    steps=0;
    while(cpu.pc!=0xc4a8 && steps++<2000) {
        assert(theron_v1_native_scene_clip_finish_step(&source,&bus,&cpu,&cycles)==
            THERON_NATIVE_CLIP_FINISH_STEP && cycles);
    }
    assert(steps<2000 && cpu.pc==0xc4a8 && cpu.sp==0xe0);
    /* The post-clip bitmap call saves MPR5 before its JSR. */
    static const uint8_t outer[]={0x70,0,0,0xff,0x27,0x46,0x6a,0x5a,0xc6,
        0xc0,0xc6,0xbf,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
        0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1e2,outer,sizeof outer);
    cpu=(TheronV1ColdCpu){.pc=0xc1f1,.sp=0xe1,.p=0,.a=0x70};
    ram[0x1e2]^=1;
    assert(!theron_v1_startup_low_us_4b33_clip_post(&bus,&cpu,&cycles));
    ram[0x1e2]^=1;
    assert(theron_v1_startup_low_us_4b33_clip_post(&bus,&cpu,&cycles));
    assert(cpu.pc==0xc515 && cpu.sp==0xdf && cycles==7 &&
        ram[0x1e0]==0xf3 && ram[0x1e1]==0xc1);
    assert(theron_v1_startup_low_us_4b33_draw_frame(&bus,&cpu));
    assert(startup_low_us_draw_phase_owns(26,&bus));
    assert(startup_low_us_draw_phase_owns(36,&bus));
    assert(!startup_low_us_draw_phase_owns(25,&bus));
    assert(!startup_low_us_draw_phase_owns(37,&bus));
    ram[0x1e0]^=1;
    assert(!theron_v1_startup_low_us_4b33_draw_frame(&bus,&cpu));
    assert(!startup_low_us_draw_phase_owns(26,&bus));
    /* The alternate sprite-bank call retains $4B50 above the caller. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    ram[0]=0x68; ram[0x1e3]=0x50; ram[0x1e4]=0x4b;
    cpu=(TheronV1ColdCpu){.pc=0x450b,.sp=0xe2,.p=0,.a=1};
    ram[0x1e6]^=1;
    assert(!theron_v1_startup_low_us_4b45_bank_step(&bus,&cpu,&cycles));
    ram[0x1e6]^=1;
    steps=0;
    while(cpu.pc!=0x4b51 && steps++<20)
        assert(theron_v1_startup_low_us_4b45_bank_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x4b51 && cpu.sp==0xe4 && cpu.a==1 && bus.mpr[6]==0x69);
    /* A zero sprite selects the bitmap wrapper with a $4B5E return. */
    ram[0x1e5]=0xff;
    cpu.pc=0x4b5c;
    assert(theron_v1_startup_low_us_4b45_tail_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x48ae && cpu.sp==0xe2);
    steps=0;
    while(cpu.pc!=0xb9a3 && steps++<20)
        assert(theron_v1_startup_low_us_4b45_bank_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0xb9a3 && cpu.sp==0xe2 && bus.mpr[5]==0x70);
    /* $B9A3 also accepts the $4B5E caller, with the stack shifted two bytes. */
    TheronV1NativeLoadedTia tia={0};
    cpu=(TheronV1ColdCpu){.pc=0xb9a3,.sp=0xe2,.p=0};
    ram[0x1e3]^=1;
    assert(!theron_v1_startup_low_us_4b45_bitmap_begin(&tia,&bus,&cpu,3));
    ram[0x1e3]^=1;
    assert(theron_v1_startup_low_us_4b45_bitmap_begin(&tia,&bus,&cpu,3));
    assert(tia.src==0x20a7 && tia.dst==0x2f09 && tia.len==21);
    cpu.pc=0xb9aa;
    assert(theron_v1_startup_low_us_4b45_bitmap_call(&bus,&cpu,&cycles));
    steps=0;
    while(cpu.pc!=0xb9ad && steps++<40)
        assert(theron_v1_startup_low_us_4b45_bitmap_helper(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0xb9ad && cpu.sp==0xe2 && ram[1]==0x5e && ram[2]==0x4b);
    assert(theron_v1_startup_low_us_4b45_bitmap_body_step(&bus,&cpu,&cycles));
    /* The alternate bitmap retains its shifted frame through the scan. */
    cpu.pc=0xb9d3; cpu.sp=0xe2;
    assert(theron_v1_startup_low_us_4b45_bitmap_body_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb9d5);
    tia=(TheronV1NativeLoadedTia){0};
    assert(theron_v1_startup_low_us_4b45_bitmap_resume_tii(&tia,&bus,&cpu,3));
    assert(tia.src==0x20aa && tia.dst==0x20b4 && tia.len==2);
    cpu.pc=0xb962; cpu.sp=0xe0;
    ram[0x1e1]=0xca; ram[0x1e2]=0xb9;
    ram[1]=0x5e; ram[2]=0x4b;
    assert(theron_v1_startup_low_us_4b45_bitmap_scan_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0xb964);
    ram[0x1e1]^=1; cpu.pc=0xb962;
    assert(!theron_v1_startup_low_us_4b45_bitmap_scan_step(&bus,&cpu,&cycles));
    /* The alternate zero-size bitmap resumes the sprite loop at $4B64. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    cpu=(TheronV1ColdCpu){.pc=0x4b64,.sp=0xe4,.p=0};
    ram[0x1e6]^=1;
    assert(!theron_v1_startup_low_us_4b64_step(&bus,&cpu,&cycles));
    ram[0x1e6]^=1;
    steps=0;
    while(cpu.pc!=0x4ba7 && steps++<20)
        assert(theron_v1_startup_low_us_4b64_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x4ba7 && cpu.sp==0xe3 && ram[0x1e5]==0x4b &&
        ram[0x1e4]==0x74 && cpu.y==0x4a && cpu.a==7);
    /* The sprite helper patches its inline bitmap descriptor in RAM. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    ram[0x1e4]=0x74; ram[0x1e5]=0x4b;
    cpu=(TheronV1ColdCpu){.pc=0x4ba7,.sp=0xe3,.p=0,.a=7,.x=0xff,.y=0x4a};
    ram[0x1e4]^=1;
    assert(!theron_v1_startup_low_us_4ba7_step(&bus,&cpu,&cycles));
    ram[0x1e4]^=1;
    steps=0;
    while(cpu.pc!=0x4bfb && cpu.pc!=0x4c40 && steps++<100)
        assert(theron_v1_startup_low_us_4ba7_step(&bus,&cpu,&cycles) && cycles);
    assert(steps<100 && cpu.sp==0xe2);
    uint8_t patched=0;
    assert(theron_v1_scene_cold_bus_read(&bus,0x4c00,&patched) && patched==0x4a);
    /* The sprite helper retains its own return below the bitmap caller. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    ram[0x1e1]=0xfd; ram[0x1e2]=0x4b; ram[0x1e3]=0xff;
    ram[0x1e4]=0x74; ram[0x1e5]=0x4b;
    cpu=(TheronV1ColdCpu){.pc=0xb9a3,.sp=0xe0,.p=0};
    tia=(TheronV1NativeLoadedTia){0};
    ram[0x1e4]^=1;
    assert(!theron_v1_startup_low_us_4ba7_bitmap_begin(&tia,&bus,&cpu,3));
    ram[0x1e4]^=1;
    assert(theron_v1_startup_low_us_4ba7_bitmap_begin(&tia,&bus,&cpu,3));
    cpu.pc=0xb9aa;
    assert(theron_v1_startup_low_us_4ba7_bitmap_call(&bus,&cpu,&cycles));
    steps=0;
    while(cpu.pc!=0xb9ad && steps++<40)
        assert(theron_v1_startup_low_us_4ba7_bitmap_helper(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0xb9ad && cpu.sp==0xe0 && ram[1]==0xfd && ram[2]==0x4b);
    /* $59AC carries $4BFD into the high byte before $59AE. */
    ram[0x1e1]=0; ram[0x1e2]=0;
    ram[1]=0xfd; ram[2]=0x4c; ram[3]=3; ram[4]=0xb9;
    cpu=(TheronV1ColdCpu){.pc=0x59ae,.sp=0xe0,.p=0};
    assert(theron_v1_startup_low_us_4ba7_bitmap_zero_pointer(&bus,cpu.pc));
    steps=0;
    while(cpu.pc!=0x4c03 && steps++<20)
        assert(theron_v1_startup_low_us_4ba7_bitmap_zero_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x4c03 && cpu.sp==0xe2);
    /* The next inline bitmap retains a different return address. */
    ram[0]=0x68; /* $4504 maps MPR5 from the live zero-page bank. */
    cpu=(TheronV1ColdCpu){.pc=0x4c03,.sp=0xe2,.p=0};
    assert(theron_v1_startup_low_us_4ba7_inline_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x48ae && cpu.sp==0xe0 && ram[0x1e1]==5 && ram[0x1e2]==0x4c);
    steps=0;
    while(cpu.pc!=0xb9a3 && steps++<20)
        assert(theron_v1_startup_low_us_4ba7_bitmap_wrapper_step(&bus,&cpu,&cycles));
    tia=(TheronV1NativeLoadedTia){0};
    assert(theron_v1_startup_low_us_4ba7_bitmap_begin(&tia,&bus,&cpu,3));
    assert(theron_v1_startup_low_us_4ba7_bitmap_pointer_at(&bus,0x21e1)==0x4c05);
    /* The second sprite setup retains the outer $4627 frame. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    cpu=(TheronV1ColdCpu){.pc=0x4b75,.sp=0xe5,.p=0,.x=0xff};
    ram[0x1e6]^=1;
    assert(!theron_v1_startup_low_us_4b75_step(&bus,&cpu,&cycles));
    ram[0x1e6]^=1;
    steps=0;
    while(cpu.pc!=0x4ba7 && steps++<20)
        assert(theron_v1_startup_low_us_4b75_step(&bus,&cpu,&cycles));
    assert(cpu.sp==0xe3 && ram[0x1e4]==0x84 && ram[0x1e5]==0x4b);
    cpu.pc=0x4b85; cpu.sp=0xe5;
    steps=0;
    while(cpu.pc!=0x48ae && steps++<20)
        assert(theron_v1_startup_low_us_4b75_step(&bus,&cpu,&cycles));
    assert(cpu.sp==0xe3 && ram[0x1e4]==0x8a && ram[0x1e5]==0x4b);
    /* The direct $4B8A bitmap caller has a third stack layout. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    ram[0]=0x68;
    cpu=(TheronV1ColdCpu){.pc=0x4b88,.sp=0xe5,.p=0};
    assert(theron_v1_startup_low_us_4b75_step(&bus,&cpu,&cycles));
    assert(cpu.pc==0x48ae && cpu.sp==0xe3 && ram[0x1e4]==0x8a);
    steps=0;
    while(cpu.pc!=0xb9a3 && steps++<20)
        assert(theron_v1_startup_low_us_4b88_bitmap_wrapper_step(&bus,&cpu,&cycles));
    tia=(TheronV1NativeLoadedTia){0};
    assert(theron_v1_startup_low_us_4b88_bitmap_begin(&tia,&bus,&cpu,3));
    cpu.pc=0xb9aa; /* Complete the inline TIA before the helper call. */
    assert(theron_v1_startup_low_us_4b88_bitmap_call(&bus,&cpu,&cycles));
    steps=0;
    while(cpu.pc!=0xb9ad && steps++<40)
        assert(theron_v1_startup_low_us_4b88_bitmap_helper(&bus,&cpu,&cycles));
    assert(cpu.sp==0xe3 && ram[1]==0x8a && ram[2]==0x4b);
    /* $C1FD jumps to $59A5 with the original caller frame on the stack. */
    memset(ram,0,sizeof ram);
    memcpy(ram+0x1e2,outer,sizeof outer);
    ram[1]=0x35; ram[2]=0x4b; ram[3]=0xe2; ram[4]=0xc1;
    cpu=(TheronV1ColdCpu){.pc=0x59a5,.sp=0xe2,.p=0,.a=1};
    ram[0x1e3]^=1;
    assert(!theron_v1_startup_low_us_4b33_zero_step(&bus,&cpu,&cycles));
    ram[0x1e3]^=1;
    steps=0;
    while(cpu.pc!=0x4b36 && steps++<20)
        assert(theron_v1_startup_low_us_4b33_zero_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0x4b36 && cpu.sp==0xe4 && ram[1]==0 && ram[2]==0);
}

/* $CE70 consumes $457D, then the next reverse copy returns to $CCBD. */
static void check_us_ce70_restore(const TheronV1SceneColdMappedBus *original)
{
    uint8_t ram[8192]={0};
    TheronV1SceneColdMappedBus bus=*original;
    bus.storage.main_ram=ram;
    bus.mpr[0]=0xff; bus.mpr[1]=0xf8; bus.mpr[2]=0x68;
    bus.mpr[3]=0x71; bus.mpr[4]=0x72; bus.mpr[5]=0x70;
    bus.mpr[6]=0x6a; bus.mpr[7]=0;
    static const uint8_t frame[]={0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,
        0x46,0x69,0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1f3,frame,sizeof frame);
    uint8_t value=0;
    assert(lus_c12c_read(&bus,0xce70,&value) && value==0x60);
    assert(lus_c12c_bytes(&bus,0x21f3,frame,sizeof frame));
    TheronV1ColdCpu cpu={.pc=0x457e,.sp=0xf4,.p=2};
    unsigned cycles=0;
    ram[0x1f5]^=1;
    assert(!theron_v1_startup_low_us_ce6f_restore_step(&bus,&cpu,&cycles));
    ram[0x1f5]^=1;
    ram[0xd6]=4; ram[0x303]=2;
    unsigned steps=0;
    while(cpu.pc!=0xccbd && steps++<30)
        assert(theron_v1_startup_low_us_ce6f_restore_step(&bus,&cpu,&cycles) && cycles);
    assert(cpu.pc==0xccbd && cpu.sp==0xf6 && steps<30);
    assert(lus_c12c_bytes(&bus,0x21f7,frame+4,sizeof frame-4));
}

/* Exercise the second JP scene setup using the original code and stack. */
static void check_jp_scene_second(const TheronV1SceneColdMappedBus *original)
{
    uint8_t ram[8192]={0};
    TheronV1SceneColdMappedBus bus=*original;
    bus.storage.main_ram=ram;
    bus.mpr[3]=0x6d; bus.mpr[5]=0x70; bus.mpr[6]=0x69;
    const uint8_t stack[]={0x6e,0x4b,0x21,0x46,0x6a,0x47,0xc6,0xad,
        0xc6,0xac,0xdb,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
        0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
    memcpy(ram+0x1e4,stack,sizeof stack);
    TheronV1ColdCpu cpu={.pc=0x4b6f,.x=0xff,.p=0x80,.sp=0xe5};
    assert(gr_low_jp_scene_second_frame(&bus,&cpu));
    ram[0x1e4]^=1;
    assert(!gr_low_jp_scene_second_frame(&bus,&cpu));
    ram[0x1e4]^=1;
    unsigned steps=0,cycles=0;
    while(cpu.pc!=0x4ba1 && steps++<8)
        assert(gr_low_jp_scene_second_step(&bus,&cpu,&cycles) && cycles);
    assert(steps==7 && cpu.sp==0xe3 && ram[0x1e4]==0x7e &&
        ram[0x1e5]==0x4b);
    assert(gr_low_jp_scene_bitmap_setup_frame(&bus,&cpu));
}

/* The US selected-slot unwind can reach the startup finish with the
 * outer $403F return still on the hardware stack. */
static void check_us_postwait_bridge(TheronV1SceneColdHost *host)
{
    TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
    TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={.line=&line};
    TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
    assert(vdc); theron_v1_vdc_device_init(vdc);
    assert(theron_v1_vdc_display_frame_begin(&display,vdc));
    assert(theron_v1_adpcm_schedule_init(&audio,44100));
    assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
    assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
    route->stage.runtime.host=*host;
    TheronV1SceneColdHost *rh=&route->stage.runtime.host;
    rh->bound=true;
    route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
    route->stage.stage2.bound=true;
    route->phase=BOOT_LOADED; route->startup_ready=true;
    route->startup_scene_active=true; route->startup_scene_sp=0xfdu;
    route->startup_play_far=true;
    route->startup_far_source.jp=false; route->speed=THERON_CPU_CLOCK_HIGH;
    rh->bus.mpr[1]=0xf8; rh->bus.mpr[2]=0x68; rh->bus.mpr[6]=0x69;
    uint8_t *ram=rh->bus.storage.main_ram;
    ram[0x1fc]=0x0c; ram[0x1fd]=0x42; ram[0x1fe]=0x3f; ram[0x1ff]=0x40;
    rh->cpu=(TheronV1ColdCpu){.pc=0x5d8c,.sp=0xfb,.p=0};
    assert(theron_v1_native_game_timed_bind(&route->startup_scene_game,
        &route->stage.stage2,sample_irq,route,rh->cpu.p));
    route->startup_scene_game.direction_source.jp=false;
    route->startup_scene_game.pose_far.caller=0x5d87;
    assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
    assert(rh->cpu.pc==0x420d && rh->cpu.sp==0xfd && !route->startup_scene_active &&
        !route->startup_play_far);
    free(vdc); free(route);
}

static void check_region(const char *path,const char *md5,bool jp,bool poison_tii)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len),*cd=calloc(1,262144),*ram=calloc(1,8192);
    uint8_t backup[2048]={0};
    assert(raw && cd && ram && fread(raw,1,(size_t)len,f)==(size_t)len); fclose(f);
    size_t base=jp?0x81800u:0x82000u;
    for(unsigned i=0;i<32u*8192u;i++) {
        size_t off=base+i, physical=off/2048u*2352u+16u+off%2048u;
        assert(physical<(size_t)len); cd[i]=raw[physical];
    }
    TheronV1NativeBootBridge b={0}; TheronV1SceneColdHost host={0};
    TheronV1SceneColdBusStorage storage={ram,8192,cd,262144,backup,2048,NULL,0,NULL,NULL,NULL};
    uint8_t mpr[]={0xff,0xf8,0x68,0x74,0x73,0x70,0x6a,0};
    assert(theron_v1_scene_cold_bus_bind(&host.bus,&storage,mpr,false));
    if(!jp && !poison_tii) check_us_second_clip(raw,(size_t)len,md5,&host.bus);
    if(!jp && !poison_tii) check_us_ce70_restore(&host.bus);
    if(jp && !poison_tii) check_jp_scene_second(&host.bus);
    host.bus.storage.read_other=test_read_io;
    host.bus.storage.write_other=test_write_io;
    lowdiv_bridge_test(&host,jp);
    cd[0x36]=jp?0x4a:0x50;
    if(jp) selected_display_bridge_test(&host,raw,(size_t)len,md5);
    assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
    cd[0x36]=jp?0x4a:0x50;
    if(!jp && !poison_tii) check_us_postwait_bridge(&host);
    if(jp) {
        TheronV1GlyphTargetSource glyph={0};
        assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,&glyph));
        live_jp_far_bridge_test(&host,&b.startup_far_source,&glyph,raw,(size_t)len,md5);
    }
    const uint8_t frame[]={jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
        jp?0x04:0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1f3,frame,sizeof frame);
    if(!jp && !poison_tii) {
        uint8_t saved_ram[8192], saved_mpr[8];
        memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,host.bus.mpr,8);
        const uint8_t live[]={0xe7,0xd1,0xcd,0xd1,0x7d,0x45,0x5c,0xd1,
          0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,
          0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        ram[0x1dd]=0x2c; ram[0x1de]=0xd1; ram[0x1df]=3;
        memcpy(ram+0x1e0,live,sizeof live);
        host.bus.mpr[3]=0x6f; host.bus.mpr[4]=0x70;
        host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x6c;
        TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
        TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={.line=&line};
        TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
        assert(vdc); theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        route->stage.runtime.host=host;
        TheronV1SceneColdHost *rh=&route->stage.runtime.host;
        route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
        route->phase=BOOT_LOADED; route->startup_ready=true;
        route->startup_far_source.jp=false; route->speed=THERON_CPU_CLOCK_HIGH;
        rh->cpu=(TheronV1ColdCpu){.pc=0x5a76,.sp=0xdc,.p=1,.a=0x0a,.x=0xaf};
        assert(startup_us_display_divide_frame(&rh->bus));
        ram[0x1ed]^=1u;
        assert(!startup_us_display_divide_frame(&rh->bus));
        ram[0x1ed]^=1u;
        unsigned n=0;
        while(rh->cpu.pc!=0xd12du && n++<20000u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(route->remaining);
        }
        assert(n<20000u && rh->cpu.sp==0xde && route->startup_low_us_draw_active);
        free(vdc); free(route);
        memcpy(ram,saved_ram,sizeof saved_ram); memcpy(host.bus.mpr,saved_mpr,8);
    }
    if(!jp && !poison_tii) {
        uint8_t saved_ram[8192],saved_mpr[8];
        memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,host.bus.mpr,8);
        const uint8_t outer[]={0xab,0x4e,0xcd,0xd1,0x7d,0x45,0x5c,0xd1,
          0x7d,0x45,0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,
          0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1e0,outer,sizeof outer);
        ram[0x1df]=0x70;
        host.bus.mpr[3]=0x6f; host.bus.mpr[4]=0x70;
        host.bus.mpr[5]=0x71; host.bus.mpr[6]=0x6c;
        TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
        TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={.line=&line};
        TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
        assert(vdc); theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        route->stage.runtime.host=host;
        TheronV1SceneColdHost *rh=&route->stage.runtime.host;
        route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
        route->phase=BOOT_LOADED; route->startup_ready=true;
        route->startup_far_source.jp=false; route->speed=THERON_CPU_CLOCK_HIGH;
        /* First display call, second glyph, as captured at $A319. */
        {
            uint8_t before[8192],mpr[8]; memcpy(before,ram,sizeof before);
            memcpy(mpr,rh->bus.mpr,8);
            TheronV1ColdCpu saved=rh->cpu;
            const uint8_t outer[]={0xcd,0xd1,0x7d,0x45,0x5c,0xd1,0x7d,0x45,
              0x27,0x46,0x6a,0x43,0xdb,0x7d,0x45,0x6f,0xce,0x7d,
              0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
            for(unsigned k=0;k<sizeof outer;k++) ram[0x100u|(uint8_t)(0xe4u+k)]=outer[k];
            ram[0x1dc]=0x7a; ram[0x1dd]=0x5e;
            ram[0x1de]=0x07; ram[0x1df]=0; ram[0x1e0]=0x70; ram[0x1e1]=0x70;
            ram[0x1e2]=0; ram[0x1e3]=0;
            ram[1]=0xd0; ram[2]=0xd1; ram[3]=0x63; ram[4]=0x5e;
            rh->cpu=(TheronV1ColdCpu){.pc=0xa319,.sp=0xdb,.a=6,.x=0,.y=0x72,.p=0};
            assert(gr_us_display_live_outer(&rh->bus));
            ram[0x1e6]^=1; assert(!gr_us_display_live_outer(&rh->bus)); ram[0x1e6]^=1;
            unsigned steps=0;
            while(rh->cpu.pc!=0xa31bu && steps++<12u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
                assert(route->remaining);
            }
            assert(steps<12u && rh->cpu.sp==0xdb && ram[0x99]==0xf0);
            /* A controlled terminator exercises the real parser's RTS. */
            ram[0x99]=0xb0; ram[0x9a]=0x20; ram[0xb0]=0;
            steps=0;
            while(rh->cpu.pc!=0x5e7bu && steps++<12u) {
                route->remaining=0;
                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<12u && rh->cpu.sp==0xdd);
            ram[0x1ff]=0x42; ram[0x100]=0x3f; ram[0x101]=0x40;
            /* A vertical-tab byte exercises the nested address JSR. */
            rh->cpu=(TheronV1ColdCpu){.pc=0xa319,.sp=0xdb,.a=6,.x=0,.y=0x72,.p=0};
            ram[0]=0x68; ram[1]=0xb0; ram[2]=0x20; ram[0xb3]=0xb0; ram[0xb4]=0x20;
            ram[0xb0]=0x0b; ram[0x07]=0x0b; ram[0x9f]=0;
            steps=0;
            while(rh->cpu.pc!=0x5debu && steps++<200u) {
                /* The controlled BSR input has been consumed. Restore the
                 * authentic inline descriptor before entering $A110. */
                if(rh->cpu.pc==0xa31bu) { ram[1]=0xd0; ram[2]=0xd1; }
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<200u && rh->cpu.sp==0xd3u);
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(route->startup_phase==START_FAR);
            assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&route->startup_far_source));
            steps=0;
            while(rh->cpu.pc!=0xda67u && steps++<100u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<100u && rh->bus.mpr[6]==0x6du);
            assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,
                &route->startup_glyph_target_source));
            TheronV1NativeBootBridge *saved_route=malloc(sizeof *route);
            Theron_V1_VdcDevice *saved_vdc=malloc(sizeof *vdc);
            assert(saved_route && saved_vdc);
            *saved_route=*route; *saved_vdc=*vdc;
            TheronV1HostLineClock saved_line=line;
            TheronV1HostAudioClockBridge saved_clock=clock;
            TheronV1AdpcmSchedule saved_audio=audio;
            TheronV1VdcDisplayClock saved_display=display;
            steps=0;
            while(rh->cpu.pc!=0x5a76u && rh->cpu.pc!=0xd1e8u && steps++<22000u) {
                if(rh->cpu.pc==0x5e7bu) {
                    assert(rh->cpu.sp==0xddu && lus_live_finish_outer(&rh->bus));
                    ram[0x1e4]^=1; assert(!lus_live_finish_outer(&rh->bus)); ram[0x1e4]^=1;
                }
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0xd1e8u && rh->cpu.sp==0xe3u && steps<22000u);
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(rh->cpu.pc==0x5e60u && rh->cpu.sp==0xe1u &&
                   ram[0x1e2]==0xeau && ram[0x1e3]==0xd1u);
            assert(route->remaining==21u || route->remaining==84u);
            steps=0;
            while(rh->cpu.pc!=0xa30au && steps++<200u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            { TheronV1NativeLoadedTia probe={0};
              assert(lus_display_tile_begin(&probe,&rh->bus,&rh->cpu,3));
              assert(probe.src==0x208eu && probe.dst==0x2f09u &&
                     probe.len==24u && probe.left==51u);
            }
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(rh->cpu.pc==0xa311u);
            steps=0;
            while(rh->cpu.pc!=0x5e78u && steps++<100000u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0x5e78u && rh->cpu.sp==0xddu && steps<100000u);
            assert(lub_word(&rh->bus,0x2001,0xd1eau) &&
                   lub_word(&rh->bus,0x2003,0x5e63u));
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(rh->cpu.pc==0xa319u && rh->cpu.sp==0xdbu &&
                   ram[0x1dc]==0x7au && ram[0x1dd]==0x5eu);
            assert(route->remaining==21u || route->remaining==84u);
            steps=0;
            while(rh->cpu.pc!=0xa110u && steps++<200u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0xa110u && rh->cpu.sp==0xd8u && steps<200u);
            assert(ram[0x1d9]==0x31u && ram[0x1da]==0xa3u &&
                   ram[0x1dc]==0x7au && ram[0x1dd]==0x5eu);
            assert(gr_nested_glyph_frame(&rh->bus,false,0xdbu));
            ram[0x1e4]^=1;
            assert(!gr_nested_glyph_frame(&rh->bus,false,0xdbu));
            ram[0x1e4]^=1;
            steps=0;
            while(rh->cpu.pc!=0x5e7bu && steps++<100000u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0x5e7bu && rh->cpu.sp==0xddu && steps<100000u);
            assert(lus_render_finish_frame(&rh->bus,&rh->cpu));
            steps=0;
            while(rh->cpu.pc!=0xd1efu && steps++<200u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                if(rr==THERON_BOOT_BRIDGE_FRAME) {
                    assert(theron_v1_host_audio_clock_next_frame(&clock)); continue;
                }
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0xd1efu && rh->cpu.sp==0xe3u && steps<200u);
            assert(lub_word(&rh->bus,0x2003,0xd1efu) && lus_live_finish_outer(&rh->bus));
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(rh->cpu.pc==0xd1ceu && rh->cpu.sp==0xe5u);
            assert(route->remaining==21u || route->remaining==84u);
            assert(rh->bus.mpr[5]==0x70u && rh->bus.mpr[6]==0x6cu);
            *route=*saved_route; *vdc=*saved_vdc;
            line=saved_line; clock=saved_clock; audio=saved_audio; display=saved_display;
            free(saved_vdc); free(saved_route);
            route->startup_phase=START_IDLE; route->startup_display_glyph_far=false;
            route->startup_ground_glyph_target_active=false;
            route->startup_far=(TheronV1StartupFarEntry){0};
            memcpy(ram,before,sizeof before); memcpy(rh->bus.mpr,mpr,8); rh->cpu=saved;
        }
        /* Actual live second-wrapper row advance reaches $A277 with
         * a saved accumulator above $A35B and $A333. */
        {
            uint8_t before[8192]; memcpy(before,ram,sizeof before);
            TheronV1ColdCpu saved= rh->cpu;
            const uint8_t live[]={0x5b,0xa3,0x05,0x33,0xa3,0x00,0x7a,0x5e,
                0x07,0x00,0x70,0x70,0x00,0x00,0xcd,0xd1};
            memcpy(ram+0x1d4,live,sizeof live);
            ram[1]=0xea; ram[2]=0xd1; ram[3]=0x63; ram[4]=0x5e;
            rh->cpu=(TheronV1ColdCpu){.pc=0xa277,.sp=0xd3,.a=5,.x=0x10,
                .y=0x0c,.p=1};
            assert(gr_us_extra_tail_parent(&rh->bus,0xd9u));
            ram[0x1d7]^=1; assert(!gr_us_extra_tail_step(&rh->bus,&rh->cpu,
                &(unsigned){0},0xd9u)); ram[0x1d7]^=1;
            unsigned steps=0;
            while(rh->cpu.pc!=0xa35cu && steps++<12u) {
                route->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
                assert(route->remaining);
            }
            assert(steps<8u && rh->cpu.sp==0xd5u && ram[0x93]==0x10u &&
                ram[0x94]==0);
            /* Finish the row advance, terminate the source string, then
             * clock the reverse copy and restore the inline return. */
            ram[0x99]=0xb0; ram[0x9a]=0x20; ram[0xb1]=0;
            steps=0;
            while(rh->cpu.pc!=0xd1efu && steps++<200u) {
                route->remaining=0;
                TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
                assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
                if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
            }
            assert(steps<200u && rh->cpu.sp==0xe1u && rh->bus.mpr[5]==0x70u &&
                !memcmp(ram+0x8e,ram+0xf09,24));
            memcpy(ram,before,sizeof before); rh->cpu=saved;
            assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,5,0x71));
        }
        rh->cpu=(TheronV1ColdCpu){.pc=0x5e78,.sp=0xdb,.p=0};
        assert(lus_display_second_owns(&rh->bus,&rh->cpu));
        ram[0x1e2]^=1; assert(!lus_display_second_owns(&rh->bus,&rh->cpu)); ram[0x1e2]^=1;
        size_t codeoff=0x1e78u;
        cd[codeoff]^=1; assert(!lus_display_second_owns(&rh->bus,&rh->cpu)); cd[codeoff]^=1;
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xa319 && rh->cpu.sp==0xd9 && route->remaining==21 &&
          ram[0x1da]==0x7a && ram[0x1db]==0x5e);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xa2fe && rh->cpu.sp==0xd7 && route->remaining==24);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xa300 && rh->cpu.y==3 && route->remaining==6);
        /* Follow the actual second-glyph body, including a non-control
         * character, using the original code and the live display frame. */
        assert(theron_v1_scene_cold_bus_write(&rh->bus,0xd1ed,0xf4) &&
               theron_v1_scene_cold_bus_write(&rh->bus,0xd1ee,0x27));
        ram[0x7f4]=0x41; ram[0x7f5]=0x0d; ram[0x07]=0; ram[0x9f]=0;
        ram[0]=0x68; ram[1]=0xea; ram[2]=0xd1; ram[3]=0x63; ram[4]=0x5e;
        unsigned n=0;
        while(rh->cpu.pc!=0x5e7bu && rh->cpu.pc!=0x5debu && n++<100000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"display second stopped %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<100000u && rh->cpu.pc==0x5debu &&
            collision_glyph_mapper_frame(&rh->bus,false,0xd6u));
        ram[0x1da]^=1; assert(!collision_glyph_mapper_frame(&rh->bus,false,0xd6u)); ram[0x1da]^=1;
        assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&route->startup_far_source));
        assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,
            &route->startup_glyph_target_source));
        n=0;
        while(rh->cpu.pc!=0xd1ceu && n++<1000000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<1000000u && rh->cpu.sp==0xe3u);
        assert(lus_us_caller_outer(&rh->bus));
        ram[0x1e4]^=1u;
        assert(!lus_us_caller_outer(&rh->bus));
        ram[0x1e4]^=1u;
        n=0;
        while(rh->cpu.pc!=0xa30au && n++<100u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<100u && rh->cpu.sp==0xdbu && rh->bus.mpr[5]==0x71u &&
            route->startup_us_display_caller && ram[1]==0xd0 && ram[2]==0xd1 &&
            ram[3]==0x63 && ram[4]==0x5e);
        n=0;
        while(rh->cpu.pc!=0xa319u && n++<100000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xdbu && route->startup_us_display_caller);
        /* The strict US replay arrives here with the $457D/$D15C
         * outer frame, not the $D1CD display frame. The caller must
         * hand off before the first instruction of the second glyph. */
        assert(lus_us_caller_outer(&rh->bus) && gr_us_display_live_outer(&rh->bus));
        ram[0x1e4]^=1u;
        assert(!gr_us_display_live_outer(&rh->bus));
        ram[0x1e4]^=1u;
        TheronV1ColdCpu saved_cpu=rh->cpu;
        uint8_t saved_all[8192]; memcpy(saved_all,ram,sizeof saved_all);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(!route->startup_us_display_caller && rh->cpu.pc==0xa2feu &&
               rh->cpu.sp==0xd9u && (route->remaining==24u || route->remaining==96u));
        assert(ram[0x1da]==0x1au && ram[0x1db]==0xa3u);
        n=0;
        while(rh->cpu.pc!=0x5e7bu && n++<100000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second glyph stop %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xddu && lus_second_finish_outer(&rh->bus));
        ram[0x1e4]^=1u;
        assert(!lus_second_finish_outer(&rh->bus));
        ram[0x1e4]^=1u;
        n=0;
        while(rh->cpu.pc!=0xd1d5u && n++<1000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second finish stop %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<1000u && rh->cpu.sp==0xe3u && rh->bus.mpr[5]==0x70u &&
            !memcmp(ram+0x8e,ram+0xf09,24));
        /* The next descriptor performs a clocked two-byte transfer and
         * calls the real display setup. Stop before the next glyph JSR. */
        bool saw_second_divide=false;
        n=0;
        while(rh->cpu.pc!=0xd1e8u && n++<2000u) {
            if(rh->cpu.pc==0xd0eau && lus_second_finish_outer(&rh->bus)) {
                ram[0x8a]=1; ram[0x8b]=0;
            }
            if(rh->cpu.pc==0x5a76u && startup_us_second_divide_frame(&rh->bus)) {
                assert(rh->cpu.sp==0xdeu);
                saw_second_divide=true;
                ram[0x1e4]^=1u;
                assert(!startup_us_second_divide_frame(&rh->bus));
                ram[0x1e4]^=1u;
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second caller stop %04x sp %02x",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<2000u && rh->cpu.sp==0xe3u && lus_second_finish_outer(&rh->bus));
        assert(ram[0x1e2]==0xe7u && ram[0x1e3]==0xd1u);
        /* The next JSR saves $D1EA, and its inline helper installs that
         * pointer before the next glyph call. */
        n=0;
        while(rh->cpu.pc!=0x5e78u && n++<200u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second glyph reentry stop %04x sp %02x",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<200u && rh->cpu.sp==0xddu && route->startup_us_display_caller &&
            lub_word(&rh->bus,0x2001,0xd1eau) && lub_word(&rh->bus,0x2003,0x5e63u));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xa319u && rh->cpu.sp==0xdbu &&
            route->startup_us_display_caller && ram[0x1dc]==0x7au && ram[0x1dd]==0x5eu);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0xa2feu && rh->cpu.sp==0xd9u &&
            !route->startup_us_display_caller);
        TheronV1NativeBootBridge *saved_route=malloc(sizeof *route);
        Theron_V1_VdcDevice *saved_vdc=malloc(sizeof *vdc);
        uint8_t *saved_cd=malloc(THERON_COLD_BUS_CD_BYTES);
        assert(saved_route && saved_vdc && saved_cd);
        *saved_route=*route; *saved_vdc=*vdc; memcpy(saved_cd,cd,THERON_COLD_BUS_CD_BYTES);
        TheronV1HostLineClock saved_line=line;
        TheronV1HostAudioClockBridge saved_clock=clock;
        TheronV1AdpcmSchedule saved_audio=audio;
        TheronV1VdcDisplayClock saved_display=display;
        /* Follow the actual second display through its indirect RTS.
         * The saved caller is $457D, with the $D15C outer frame. */
        n=0;
        while(rh->cpu.pc!=0xd1efu && n++<100000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xe3u && lus_second_finish_outer(&rh->bus) &&
            lub_word(&rh->bus,0x2003,0xd1efu));
        ram[0x1e4]^=1u;
        assert(!lus_second_finish_outer(&rh->bus));
        ram[0x1e4]^=1u;
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0x457eu && rh->cpu.sp==0xe5u &&
            (route->remaining==21u || route->remaining==84u));
        /* Continue the actual second wrapper through the saved $D15C
         * return. The consumed $457D slot may be overwritten by TDD. */
        uint8_t old_restore_lo,old_restore_len;
        assert(theron_v1_scene_cold_bus_read(&rh->bus,0x459a,&old_restore_lo));
        assert(theron_v1_scene_cold_bus_read(&rh->bus,0x459e,&old_restore_len));
        assert(theron_v1_native_game_command_us_second_restore_frame(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!theron_v1_native_game_command_us_second_restore_frame(&rh->bus));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0x4599u && n++<1000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second restore stop %04x sp %02x",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<1000u && rh->cpu.sp==0xe5u && rh->cpu.a==0xffu &&
            gr_eq(&rh->bus,0x459eu,0u));
        /* Zero denotes 65536 bytes. The bounded RAM owner must reject it.
         * Use a controlled three-byte operand to exercise its supported
         * reverse copy and actual RTS without fabricating the payload. */
        unsigned unsupported_cycles=0;
        TheronV1ColdCpu before_tdd=rh->cpu;
        assert(!theron_v1_native_game_command_reference_restore_step(
            &rh->bus,&rh->cpu,false,&unsupported_cycles));
        assert(!memcmp(&before_tdd,&rh->cpu,sizeof before_tdd));
        uint8_t src[3],dst;
        for(unsigned k=0;k<3;k++)
            assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0x23feu-k),&src[k]));
        assert(theron_v1_scene_cold_bus_write(&rh->bus,0x459e,3));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(rh->cpu.pc==0x45a0u && rh->cpu.sp==0xe5u &&
            (route->remaining==35u*3u || route->remaining==35u*12u));
        for(unsigned k=0;k<3;k++) {
            assert(theron_v1_scene_cold_bus_read(&rh->bus,(uint16_t)(0x20bbu-k),&dst));
            assert(dst==src[k]);
        }
        n=0;
        while(rh->cpu.pc!=0xd15du && n++<10u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<10u && rh->cpu.sp==0xe7u && lus_second_post_frame(&rh->bus));
        ram[0x1e8]^=1u;
        assert(!lus_second_post_frame(&rh->bus));
        ram[0x1e8]^=1u;
        n=0;
        while(rh->cpu.pc!=0x5a76u && n++<10u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<10u && rh->cpu.sp==0xe5u && ram[0x1e6]==0x6au &&
            ram[0x1e7]==0xd1u && rh->cpu.a==10u);
        assert(route->remaining==21u || route->remaining==84u);
        assert(startup_us_post_divide_frame(&rh->bus));
        ram[0x1e8]^=1u;
        assert(!startup_us_post_divide_frame(&rh->bus));
        ram[0x1e8]^=1u;
        n=0;
        while(rh->cpu.pc!=0xd181u && n++<5000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"second divide stop %04x sp %02x",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<5000u && rh->cpu.sp==0xe7u);
        ram[0x1e8]^=1u;
        assert(!lus_second_post_frame(&rh->bus));
        ram[0x1e8]^=1u;
        n=0;
        while(rh->cpu.pc!=0x4540u && n++<100u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<100u && rh->cpu.sp==0xe3u && ram[0x1e4]==0xa8u &&
            ram[0x1e5]==0xd1u && ram[0x1e6]==0x84u && ram[0x1e7]==0xd1u);
        assert(rh->cpu.x==0x37u && rh->cpu.a==4u &&
            (route->remaining==21u || route->remaining==84u));
        n=0;
        while(rh->cpu.pc!=0xd1aau && n++<200u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected inline stop %04x sp %02x",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<200u && rh->cpu.sp==0xe3u && ram[0x1e4]==0x7du &&
            ram[0x1e5]==0x45u && ram[0x1e6]==0x84u && ram[0x1e7]==0xd1u);
        /* The second selected helper returns into the $D184 frame, not
         * $D15C. Run the actual self-patching stores and clocked TII. */
        assert(lus_ninth_post_frame(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_ninth_post_frame(&rh->bus));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0xd1c2u && n++<40u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<40u && rh->cpu.sp==0xe3u);
        uint8_t src0,src1,dst0,dst1;
        assert(lub_r(&rh->bus,0x208c,&src0) && lub_r(&rh->bus,0x208d,&src1));
        route->remaining=0;
        TheronV1BootBridgeResult tr=theron_v1_native_boot_bridge_step(route,1000);
        assert(tr==THERON_BOOT_BRIDGE_STEP || tr==THERON_BOOT_BRIDGE_FRAME);
        if(tr==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        while(route->tia.active && n++<100u) {
            route->remaining=0;
            tr=theron_v1_native_boot_bridge_step(route,1000);
            assert(tr==THERON_BOOT_BRIDGE_STEP || tr==THERON_BOOT_BRIDGE_FRAME);
            if(tr==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100u && rh->cpu.pc==0xd1c9u &&
            lub_r(&rh->bus,0x20ba,&dst0) && lub_r(&rh->bus,0x20bb,&dst1) &&
            dst0==src0 && dst1==src1);
        while(rh->cpu.pc!=0xd0eau && n++<120u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"ninth tail stop pc=%04x sp=%02x n=%u\n",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<120u && rh->cpu.sp==0xdfu && lub_word(&rh->bus,0x21e0,0xd1e7u) &&
            lub_word(&rh->bus,0x21e2,0xd1cdu) && lub_word(&rh->bus,0x21e4,0x457du));
        /* The nested rectangle reaches the same display routine with
         * $D1E7 above its $D1CD local return. Exercise the real divide,
         * stack and JSR after the display RTS through the public bridge. */
        ram[0x8a]=1u; ram[0x8b]=2u;
        n=0;
        unsigned divides=0;
        while(rh->cpu.pc!=0x5e60u && n++<100000u) {
            if(rh->cpu.pc==0x5a76u) ++divides;
            if(rh->cpu.pc==0xd0eau) {
                ram[0x1e2]^=1u;
                assert(!selected_display_frame(&rh->bus,false,rh->cpu.sp,0));
                ram[0x1e2]^=1u;
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"ninth display stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && divides>0u && rh->cpu.sp==0xdfu &&
            lub_word(&rh->bus,0x21e0,0xd1eau) &&
            lub_word(&rh->bus,0x21e2,0xd1cdu) && lus_ninth_post_frame(&rh->bus));
        /* The next display wrapper uses the same source but keeps the
         * $D1CD/$457D/$D184 frame. Follow its real inline exchange, mapper,
         * and timed glyph transfer to the pixel-loop handoff. */
        assert(lus_display_glyph_frame(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_display_glyph_frame(&rh->bus));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0xa2a4u && n++<300u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"ninth glyph stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<300u && rh->cpu.sp==0xd9u && rh->bus.mpr[5]==0x71u &&
            lub_word(&rh->bus,0x2001,0xd1eau) && lub_word(&rh->bus,0x2003,0x5e63u) &&
            lub_word(&rh->bus,0x21da,0x5e77u));
        /* Complete the source pixel loop and its RTS. The second glyph
         * retains the same selected BSR below the saved mapper frame. */
        n=0;
        while(rh->cpu.pc!=0x5e78u && n++<100000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected pixel stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xdbu &&
            lub_word(&rh->bus,0x21e2,0xd1cdu) &&
            lub_word(&rh->bus,0x21e6,0xd184u) && lus_display_second_frame(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_display_second_frame(&rh->bus));
        ram[0x1e6]^=1u;
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
            rh->cpu.pc==0xa319u && rh->cpu.sp==0xd9u && route->remaining==21u);
        n=0;
        while(rh->cpu.pc!=0xa291u && rh->cpu.pc!=0xa110u &&
              rh->cpu.pc!=0x5e7bu && n++<100u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected second glyph stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100u);
        /* The selected optional glyph may first execute the direct address
         * path. Follow the actual source until its nested mapper handoff. */
        bool saw_nested_address=false;
        n=0;
        while(rh->cpu.pc!=0x5debu && rh->cpu.pc!=0x5e7bu && n++<100000u) {
            if(rh->cpu.pc==0xa110u) {
                /* Exercise the alternate source branch with equal glyph
                 * selectors; the preceding real wrapper supplied the frame. */
                assert(theron_v1_scene_cold_bus_write(&rh->bus,0x2007u,0x0bu));
                assert(theron_v1_scene_cold_bus_write(&rh->bus,0x209fu,0x00u));
            }
            if(rh->cpu.pc==0xa291u && rh->cpu.sp==0xd3u &&
               gr_nested_glyph_frame(&rh->bus,false,0xd9u)) {
                saw_nested_address=true;
                assert(collision_glyph_address_frame(&rh->bus,false,0xd6u));
                ram[0x1d7]^=1u;
                assert(!collision_glyph_address_frame(&rh->bus,false,0xd6u));
                ram[0x1d7]^=1u;
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected address stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u);
        assert(saw_nested_address && rh->cpu.pc==0x5debu && rh->cpu.sp==0xd1u &&
            collision_glyph_mapper_frame(&rh->bus,false,0xd6u));
        n=0;
        while(rh->cpu.pc!=0xa294u && n++<100000u) {
            if(rh->cpu.pc==0x45e3u && rh->cpu.sp==0xcfu) {
                StartupBus ctx={.bus=&rh->bus};
                TheronV1HostCpuIrqBus io={.context=&ctx,.peek=startup_read};
                assert(lus_display_glyph_host_frame(&io));
                ram[0x1e6]^=1u;
                assert(!lus_display_glyph_host_frame(&io));
                ram[0x1e6]^=1u;
            }
            /* The real frontend consumes audio while the glyph draws. */
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"nested far stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xd3u && rh->bus.mpr[6]==0x6cu &&
            gr_nested_glyph_frame(&rh->bus,false,0xd9u));
        n=0;
        while(rh->cpu.pc!=0x5e7bu && n++<100000u) {
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"nested address return stop %04x sp %02x n %u result %d\n",
                    rh->cpu.pc,rh->cpu.sp,n,r);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        /* The third display uses the second glyph but a distinct
         * $D184/$D19E enclosing frame. Its epilogue is a separate handoff. */
        assert(n<100000u && rh->cpu.sp==0xdbu &&
            lus_display_finish_owns(&rh->bus,&rh->cpu));
        n=0;
        while(rh->cpu.pc!=0x59a5u && n++<1000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<1000u && rh->cpu.sp==0xdfu && rh->cpu.a==5u &&
            lub_word(&rh->bus,0x2001,0xd1eau));
        uint8_t savedlo,savedhi;
        assert(lub_r(&rh->bus,0x21e0,&savedlo) && lub_r(&rh->bus,0x21e1,&savedhi));
        ram[0x1e6]^=1u;
        unsigned reject_cycles=0;
        assert(!lus_display_post_map_step(&rh->bus,&rh->cpu,&reject_cycles));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0xd1efu && n++<30u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected display jump stop %04x sp %02x n %u",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<30u && rh->cpu.sp==0xe1u && lub_word(&rh->bus,0x2003,0xd1efu) &&
            lub_word(&rh->bus,0x2001,(uint16_t)(savedlo|((unsigned)savedhi<<8))));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
            rh->cpu.pc==0xd1ceu && rh->cpu.sp==0xe3u);
        assert(lus_us_caller_outer(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_us_caller_outer(&rh->bus));
        ram[0x1e6]^=1u;
        assert(lub_word(&rh->bus,0x21e6,0xd184u) || lub_word(&rh->bus,0x21e6,0xd19eu));
        n=0;
        while(rh->cpu.pc!=0xa319u && n++<500u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected third glyph stop %04x sp %02x n %u result %d",rh->cpu.pc,rh->cpu.sp,n,r);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<500u && rh->cpu.sp==0xdbu && lub_word(&rh->bus,0x21dc,0x5e7au) &&
            lub_word(&rh->bus,0x2001,0xd1d0u) && lus_us_caller_outer(&rh->bus));
        n=0;
        while(rh->cpu.pc!=0xa110u && rh->cpu.pc!=0xa291u && n++<100u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"selected third nested glyph stop %04x sp %02x n %u",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100u && rh->cpu.sp==0xd8u &&
            (lub_word(&rh->bus,0x21d9,0xa331u) || lub_word(&rh->bus,0x21d9,0xa33fu)) &&
            lus_us_caller_outer(&rh->bus));
        assert(rh->cpu.pc==0xa110u && lub_word(&rh->bus,0x21d9,0xa331u) &&
            gr_nested_glyph_frame(&rh->bus,false,0xdbu));
        ram[0x1e6]^=1u;
        assert(!gr_nested_glyph_frame(&rh->bus,false,0xdbu));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0x5e7bu && n++<100000u) {
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third selected nested stop %04x sp %02x n %u",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<100000u && rh->cpu.sp==0xddu &&
            rh->bus.mpr[5]==0x71u && lus_third_finish_outer(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_third_finish_outer(&rh->bus));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0x59a5u && n++<1000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<1000u && rh->cpu.sp==0xe1u && rh->cpu.a==5u &&
            lub_word(&rh->bus,0x2001,0xd1d0u));
        n=0;
        while(rh->cpu.pc!=0xd1d5u && n++<30u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third display post-map stop %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<30u && rh->cpu.sp==0xe3u && lub_word(&rh->bus,0x2003,0xd1d5u) &&
            lus_live_caller_code(&rh->bus));
        n=0;
        bool divided=false;
        while(rh->cpu.pc!=0xd1e8u && n++<20000u) {
            if(rh->cpu.pc==0xd0eau) {
                /* Captured at $D0EA in the US cold replay of the original
                 * ZIP, frame 3143. The trace supplies the live coordinates
                 * and $2300 table used by the reverse copy. */
                static const uint8_t zp[]={0xff,0xff,0x96,0x00,0x96,0x00,0x00,0x04,0x08,0x27,0x00,0x1c,0x90,0x00,0x10,0x00};
                static const uint8_t table[]={0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x0d,0x0d,0x00,0x00,0x03,0x00,0x00,0xa0,0x03,0x00,0x01,0x01,0x00,0x02,0x09,0x0d,0x01,0x00,0x03,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00};
                for(unsigned j=0;j<sizeof zp;j++)
                    assert(theron_v1_scene_cold_bus_write(&rh->bus,0x2088u+j,zp[j]));
                for(unsigned j=0;j<sizeof table;j++)
                    assert(theron_v1_scene_cold_bus_write(&rh->bus,0x2300u+j,table[j]));
            }
            if(rh->cpu.pc==0x5a76u) {
                divided=true;
                assert(startup_us_third_divide_frame(&rh->bus));
                ram[0x1e6]^=1u;
                assert(!startup_us_third_divide_frame(&rh->bus));
                ram[0x1e6]^=1u;
            }
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third display divide stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(divided && n<20000u && rh->cpu.sp==0xe3u &&
            lub_word(&rh->bus,0x2003,0xd1d5u) && gr_eq(&rh->bus,0xd1e8,0x20u));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
            rh->cpu.pc==0x5e60u && rh->cpu.sp==0xe1u &&
            lub_word(&rh->bus,0x21e2,0xd1eau) && lus_third_glyph_frame(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_third_glyph_frame(&rh->bus));
        ram[0x1e6]^=1u;
        n=0;
        while(rh->cpu.pc!=0x5e63u && n++<30u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third glyph helper stop %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<30u && rh->cpu.sp==0xe1u && lub_word(&rh->bus,0x2001,0xd1eau) &&
            lub_word(&rh->bus,0x2003,0x5e63u));
        n=0;
        while(rh->cpu.pc!=0xa30au && n++<80u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third glyph renderer stop %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<80u && rh->cpu.sp==0xdbu && rh->bus.mpr[5]==0x71u &&
            lus_display_tile_frame(&rh->bus) && lus_display_tile_live(&rh->bus));
        n=0; bool copied=false, pixels=false;
        while(rh->cpu.pc!=0x5e78u && n++<100000u) {
            if(rh->cpu.pc==0xa30au) {
                copied=true;
                ram[0x1e6]^=1u;
                assert(!lus_display_tile_frame(&rh->bus));
                ram[0x1e6]^=1u;
            }
            if(rh->cpu.pc==0xa2a4u) pixels=true;
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,
                    THERON_V1_ADPCM_MIX_MAX)>0u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third glyph pixels stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(copied && pixels && n<100000u && rh->cpu.sp==0xddu &&
            rh->bus.mpr[5]==0x71u && lub_word(&rh->bus,0x2001,0xd1eau));
        assert(lus_display_second_owns(&rh->bus,&rh->cpu) &&
            lus_display_second_live(&rh->bus));
        ram[0x1e6]^=1u;
        assert(!lus_display_second_owns(&rh->bus,&rh->cpu));
        ram[0x1e6]^=1u;
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
            rh->cpu.pc==0xa319u && rh->cpu.sp==0xdbu &&
            lub_word(&rh->bus,0x21dc,0x5e7au));
        n=0;
        while(rh->cpu.pc!=0xa110u && rh->cpu.pc!=0xa291u &&
              rh->cpu.pc!=0x5e7bu && n++<20000u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third second glyph stop %04x sp %02x n %u\n",
                    rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<20000u && rh->cpu.pc==0xa110u && rh->cpu.sp==0xd8u &&
            lub_word(&rh->bus,0x21d9,0xa331u) &&
            lub_word(&rh->bus,0x21dc,0x5e7au) &&
            lus_third_glyph_frame(&rh->bus));
        /* Continue the authentic third glyph through its inline RTS and
         * reverse mapper copy, retaining the selected local BSR. */
        n=0; bool third_rts=false,third_restore=false;
        while(rh->cpu.pc!=0xd185u && rh->cpu.pc!=0xd19fu && n++<100000u) {
            if(rh->cpu.pc==0xd1efu && rh->cpu.sp==0xe3u) {
                third_rts=true;
                /* The live $4599 trace shows Y=$1B. The preceding
                 * $4582 LDY $D6 loads that saved row offset. */
                assert(theron_v1_scene_cold_bus_write(&rh->bus,0x20d6,0x1b));
                assert(theron_v1_native_game_command_us_third_restore_frame(&rh->bus));
                ram[0x1e6]^=1u;
                assert(!theron_v1_native_game_command_us_third_restore_frame(&rh->bus));
                ram[0x1e6]^=1u;
            }
            if(rh->cpu.pc==0x457eu && rh->cpu.sp==0xe5u) third_restore=true;
            if(rh->cpu.pc==0x4599u) {
                /* Native cold replay's $4599 TDD has source low $19
                 * and length $0002. Check the computed operands. */
                uint8_t lo, len;
                assert(theron_v1_scene_cold_bus_read(&rh->bus,0x459au,&lo) &&
                       theron_v1_scene_cold_bus_read(&rh->bus,0x459eu,&len));
                assert(rh->cpu.y==0x1bu && lo==0x19u && len==2u);
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third restore stop %04x sp %02x n %u\n",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,THERON_V1_ADPCM_MIX_MAX)>0u);
            }
        }
        assert(n<100000u && third_rts && third_restore && rh->cpu.sp==0xe7u);
        bool nested_tail=false,table_copied=false;
        uint8_t expected_tail[4]={0};
        for(n=0;n<40u && rh->cpu.pc!=0xd1a6u;n++) {
            if(rh->cpu.pc==0xd185u) {
                assert(lus_third_display_tail_frame(&rh->bus));
                ram[0x1e8]^=1u;
                assert(!lus_third_display_tail_frame(&rh->bus));
                ram[0x1e8]^=1u;
            }
            if(rh->cpu.pc==0xd187u) {
                for(unsigned j=0;j<4;j++)
                    assert(lub_r(&rh->bus,(uint16_t)(0x2998u+4u*j+rh->cpu.x),&expected_tail[j]));
            }
            if(rh->cpu.pc==0xd19du) {
                table_copied=true;
                for(unsigned j=0;j<4;j++) {
                    uint8_t value=0;
                    assert(lub_r(&rh->bus,(uint16_t)(0x208au+j),&value) && value==expected_tail[j]);
                }
            }
            if(rh->cpu.pc==0xd1a2u) {
                nested_tail=true;
                assert(rh->cpu.sp==0xe5u && lub_word(&rh->bus,0x21e6,0xd19e));
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<40u && nested_tail && table_copied && rh->cpu.pc==0xd1a6u && rh->cpu.sp==0xe5u &&
            rh->cpu.x==0x37u && rh->cpu.a==4u);
        /* The real third inline descriptor consumes $D1A8 and returns
         * $D1AA while retaining the $457D and $D19E frames. */
        assert(lub_word(&rh->bus,0x21e6,0xd19e));
        bool third_helper=false;
        for(n=0;n<200u && rh->cpu.pc!=0xd1aau;n++) {
            if(rh->cpu.pc==0x4540u) {
                third_helper=true;
                assert(rh->cpu.sp==0xe3u && lub_word(&rh->bus,0x21e4,0xd1a8));
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"third helper stop %04x sp %02x n %u\n",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(third_helper && n<200u && rh->cpu.pc==0xd1aau && rh->cpu.sp==0xe3u &&
               lub_word(&rh->bus,0x21e4,0x457d) && lub_word(&rh->bus,0x21e6,0xd19e));
        bool local_rts=false, outer_rts=false, outer_restore=false;
        for(n=0;n<20000u && rh->cpu.pc!=0x4628u;n++) {
            if(rh->cpu.pc==0xd1a1u) {
                local_rts=true;
                assert(rh->cpu.sp==0xe7u && lub_word(&rh->bus,0x21e8,0x457d));
            }
            if(rh->cpu.pc==0x457eu && rh->cpu.sp==0xe9u) {
                outer_rts=true;
                assert(lub_word(&rh->bus,0x21ea,0x4627));
                assert(theron_v1_native_game_command_us_third_restore_frame(&rh->bus));
                ram[0x1ea]^=1u;
                assert(!theron_v1_native_game_command_us_third_restore_frame(&rh->bus));
                ram[0x1ea]^=1u;
            }
            if(outer_rts && rh->cpu.pc==0x45a4u) outer_restore=true;
            route->remaining=0;
            uint16_t pc=rh->cpu.pc;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"outer stop %04x -> %04x sp %02x n %u\n",pc,rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
            if(audio.pending>512u) {
                int16_t mix[THERON_V1_ADPCM_MIX_MAX*2u]={0};
                assert(theron_v1_adpcm_schedule_mix(&audio,mix,THERON_V1_ADPCM_MIX_MAX)>0u);
            }
        }
        assert(n<20000u && local_rts && outer_rts && outer_restore &&
               rh->cpu.pc==0x4628u && rh->cpu.sp==0xebu);
        assert(route->startup_phase==START_RESTORE && route->startup_low_us_restore);
        n=0;
        while(rh->cpu.pc!=0xdb44u && n++<30u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<30u && rh->cpu.sp==0xeeu && rh->bus.mpr[6]==0x6au &&
               route->startup_low_us_resume && !route->startup_low_us_restore);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
               rh->cpu.pc==0xdb46u);
        n=0;
        while(rh->cpu.pc!=0xdb68u && n++<10u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<10u && rh->cpu.sp==0xeeu && lub_third_dispatch_frame(&rh->bus));
        ram[0x1ed]^=1u;
        assert(!lub_third_dispatch_frame(&rh->bus));
        ram[0x1ed]^=1u;
        n=0;
        while(rh->cpu.pc!=0xdb9eu && rh->cpu.pc!=0xdbc6u &&
              rh->cpu.pc!=0xdb6eu && n++<40u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<40u && rh->cpu.sp==0xeeu);
        assert(rh->cpu.pc==0xdb6eu);
        bool called=false, indexed=false;
        for(n=0;n<30u && rh->cpu.pc!=0xd6a8u && rh->cpu.pc!=0xdb71u;n++) {
            if(rh->cpu.pc==0xd6a1u) {
                called=true;
                assert(rh->cpu.sp==0xec && lub_word(&rh->bus,0x21ed,0xdb70));
            }
            if(rh->cpu.pc==0x5b99u) {
                indexed=true;
                assert(rh->cpu.sp==0xe9 && lub_word(&rh->bus,0x21ea,0xd6a4));
            }
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP && r!=THERON_BOOT_BRIDGE_FRAME)
                fprintf(stderr,"predicate stop %04x sp %02x n %u\n",rh->cpu.pc,rh->cpu.sp,n);
            assert(r==THERON_BOOT_BRIDGE_STEP || r==THERON_BOOT_BRIDGE_FRAME);
            if(r==THERON_BOOT_BRIDGE_FRAME) assert(theron_v1_host_audio_clock_next_frame(&clock));
        }
        assert(n<30u && called && indexed &&
               rh->cpu.pc==0xdb71u);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
               rh->cpu.pc==0xdb73u);









        assert(theron_v1_scene_cold_bus_write(&rh->bus,0x459a,old_restore_lo));
        assert(theron_v1_scene_cold_bus_write(&rh->bus,0x459e,old_restore_len));
        rh->cpu=saved_cpu; memcpy(ram,saved_all,sizeof saved_all);
        *route=*saved_route; *vdc=*saved_vdc; memcpy(cd,saved_cd,THERON_COLD_BUS_CD_BYTES);
        line=saved_line; clock=saved_clock; audio=saved_audio; display=saved_display;
        free(saved_route); free(saved_vdc); free(saved_cd);
        route->remaining=0; route->startup_us_display_caller=false;
        /* Independently check the wrapper epilogue after the glyph returns.
         * The gateway above remains a separate ownership boundary. */
        /* Independently check the wrapper epilogue after the glyph returns.
         * The gateway above remains a separate ownership boundary. */
        ram[0x1e2]=0xcd; ram[0x1e3]=0xd1;
        rh->cpu=(TheronV1ColdCpu){.pc=0x5e7b,.sp=0xdb,.p=0};
        ram[0x1dc]=0x42; ram[0x1dd]=0x13; ram[0x1de]=0x70; ram[0x1df]=0x70;
        assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,4,0x70));
        assert(theron_v1_scene_cold_bus_set_mpr(&rh->bus,5,0x71));
        n=0;
        while(rh->cpu.pc!=0x59a5u && n++<1000u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<1000u && rh->cpu.sp==0xdf && rh->bus.mpr[5]==0x70 &&
            ram[0x873]==0x13 && !memcmp(ram+0x8e,ram+0xf09,24));
        free(vdc); free(route);
        memcpy(ram,saved_ram,sizeof saved_ram); memcpy(host.bus.mpr,saved_mpr,8);
    }
    if(jp) {
        /* Actual second-outline frame observed at the horizontal return.
         * Exercise both exit and another row through the public bridge. */
        uint8_t saved_ram[8192], saved_mpr[8];
        memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,host.bus.mpr,8);
        const uint8_t frame2[]={0x21,0x46,0x6a,0xc0,0xd9,0x77,0x45,
            0xe8,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
            0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        ram[0x1e1]=0x85; ram[0x1e2]=0xba;
        memcpy(ram+0x1e6,frame2,sizeof frame2);
        host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x69;
        TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
        TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={.line=&line};
        route->stage.runtime.host=host;
        TheronV1SceneColdHost *rh=&route->stage.runtime.host;
        route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
        route->phase=BOOT_LOADED; route->startup_ready=true;
        route->startup_far_source.jp=true; route->speed=THERON_CPU_CLOCK_HIGH;
        assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
            &route->game.scene_main_source));
        rh->cpu=(TheronV1ColdCpu){.pc=0xbacf,.sp=0xe0,.p=0};
        assert(theron_v1_startup_bacf_owns(&rh->bus,&rh->cpu));
        ram[0x1e1]^=1; assert(!theron_v1_startup_bacf_owns(&rh->bus,&rh->cpu)); ram[0x1e1]^=1;
        size_t codeoff=8u*8192u+(0xbacfu&8191u);
        cd[codeoff]^=1; unsigned cycles=0;
        assert(!theron_v1_startup_bacf_step(&rh->bus,&rh->cpu,&cycles)); cd[codeoff]^=1;
        ram[0xb9]=3; ram[0xbb]=0;
        unsigned n=0;
        while(rh->cpu.pc!=0xba86u && n++<30u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(route->remaining);
        }
        assert(n<30u && rh->cpu.sp==0xe2 && rh->cpu.a==0xfbu);
        /* The second outline resumes four stack bytes below the first.
         * Equal endpoints skip drawing, restore Y and read the next record. */
        ram[0xae]=7; ram[0xb0]=7; ram[0x1e3]=0x12; n=0;
        while(rh->cpu.pc!=0xba58u && n++<20u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(route->remaining);
        }
        assert(n<20u && rh->cpu.sp==0xe3 && rh->cpu.y==0x12);
        /* The second outline's terminator restores its saved pointer,
         * then jumps through the second inline descriptor and returns
         * through the actual far frame. */
        TheronV1AdpcmSchedule ba_audio={0}; TheronV1VdcDisplayClock ba_display={0};
        Theron_V1_VdcDevice *ba_vdc=calloc(1,sizeof *ba_vdc); uint8_t ba_control=0;
        assert(ba_vdc); theron_v1_vdc_device_init(ba_vdc);
        assert(theron_v1_vdc_display_frame_begin(&ba_display,ba_vdc));
        assert(theron_v1_adpcm_schedule_init(&ba_audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&ba_display,&ba_control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&ba_audio));
        ram[1]=0x6d; ram[2]=0x4e; ram[3]=0x56; ram[4]=0xba;
        rh->cpu.y=5; ram[0x1e4]=0x6d; ram[0x1e5]=0x4e; n=0;
        while(rh->cpu.pc!=0x4622u && n++<100u) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"finish stopped %04x sp %02x result %u\n",
                rh->cpu.pc,rh->cpu.sp,(unsigned)r);
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<100u && rh->cpu.sp==0xe7 && route->startup_low_jp_restore);
        assert(ram[1]==0x6d && ram[2]==0x4e && ram[3]==0x73 && ram[4]==0x4e);
        free(ba_vdc);
        route->startup_phase=START_IDLE; route->startup_low_jp_restore=false;
        rh->cpu=(TheronV1ColdCpu){.pc=0xbacf,.sp=0xe0,.p=0};
        ram[0x1e1]=0x85; ram[0x1e2]=0xba;
        ram[0xb9]=20; ram[0xbb]=1; n=0;
        while(rh->cpu.pc!=0xbae5u && n++<80u) {
            route->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(route,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"row stopped %04x sp %02x result %u\n",
                rh->cpu.pc,rh->cpu.sp,(unsigned)rr);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
            assert(route->remaining);
        }
        assert(n<80u && rh->cpu.sp==0xde && ram[0xb9]==13 && ram[0xbb]==0);
        free(route); memcpy(ram,saved_ram,sizeof saved_ram); memcpy(host.bus.mpr,saved_mpr,8);
    }
    if(jp) {
        uint8_t saved_ram[8192],saved_mpr[8];
        memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,host.bus.mpr,8);
        const uint8_t outer[]={0xe8,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,
            0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        memcpy(ram+0x1ed,outer,sizeof outer);
        host.bus.mpr[3]=0x6f; host.bus.mpr[4]=0x70;
        host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x6a;
        TheronV1NativeBootBridge *route=calloc(1,sizeof *route); assert(route);
        TheronV1HostLineClock line={0};
        TheronV1HostAudioClockBridge clock={.line=&line};
        route->stage.runtime.host=host;
        TheronV1SceneColdHost *rh=&route->stage.runtime.host;
        route->stage.stage2.host=rh; route->stage.stage2.audio=&clock;
        route->phase=BOOT_LOADED; route->startup_ready=true;
        route->startup_far_source.jp=true; route->speed=THERON_CPU_CLOCK_HIGH;
        /* The bridge exists during startup. The source-owned main-loop
         * entry changes Accept to I, and the latch survives service calls. */
        assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
            &route->game.scene_main_source));
        rh->bus.mpr[2]=0x68;
        TheronV1ColdCpu saved_input_cpu=rh->cpu;
        rh->cpu.pc=0x4050;
        uint8_t input_bit=0;
        assert(!theron_v1_native_boot_bridge_gameplay_ready(route));
        assert(theron_v1_host_native_pad_add(THERON_HOST_PAD_TITLE_RUN,
            M12_MENU_INPUT_ACCEPT,0,&input_bit) && input_bit==THERON_PAD_RUN);
        route->phase=BOOT_GAME;
        assert(theron_v1_native_boot_bridge_gameplay_ready(route));
        cd[0x50]^=1;
        assert(!theron_v1_native_boot_bridge_gameplay_ready(route));
        cd[0x50]^=1;
        observe_gameplay_entry(route);
        route->phase=BOOT_LOADED;
        assert(theron_v1_native_boot_bridge_gameplay_ready(route));
        assert(theron_v1_host_native_pad_add(THERON_HOST_PAD_DUNGEON,
            M12_MENU_INPUT_ACCEPT,0,&input_bit) && input_bit==THERON_PAD_I);
        route->gameplay_ready=false;
        rh->cpu=saved_input_cpu;

        assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
            &route->game.scene_main_source));
        rh->cpu=(TheronV1ColdCpu){.pc=0xd961,.sp=0xec,.p=2,.a=2,.x=0};
        assert(gr_low_jp_slot_render_owns(&rh->bus,&rh->cpu));
        ram[0x1ed]^=1; assert(!gr_low_jp_slot_render_owns(&rh->bus,&rh->cpu));
        ram[0x1ed]^=1;
        for(unsigned n=0;rh->cpu.pc!=0xd965u && n<100;n++) {
            route->remaining=0;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            assert(result==THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd965u && rh->cpu.sp==0xeau &&
            ram[0x1eb]==0x77 && ram[0x1ec]==0x45);
        for(unsigned n=0;rh->cpu.pc!=0xd977u && rh->cpu.pc!=0xd97cu && n<16;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd97cu);
        /* Exercise the opposite carry branch with a live RAM operand. */
        rh->cpu.pc=0xd965u; rh->cpu.sp=0xeau; ram[0x97b]=1;
        for(unsigned n=0;rh->cpu.pc!=0xd977u && n<16;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd977u && rh->cpu.a==0 && !(rh->cpu.p&1u));
        for(unsigned n=0;rh->cpu.pc!=0xd9d9u && n<16;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd9d9u && rh->cpu.sp==0xe7u &&
            ram[0x1e9]==0x78 && ram[0x1ea]==0xd9 && ram[0x1e8]==0 &&
            ram[0x14]==0 && ram[0x15]==1 && ram[0x16]==0x19 && ram[0x17]==0);
        ram[0x1e9]^=1; assert(!gr_low_jp_product_setup_owns(&rh->bus,&rh->cpu));
        ram[0x1e9]^=1;
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==
            THERON_BOOT_BRIDGE_STEP && route->remaining==21);
        assert(rh->cpu.pc==0x59b9u && rh->cpu.sp==0xe5u &&
            ram[0x1e6]==0xdb && ram[0x1e7]==0xd9 &&
            ram[0x1e9]==0x78 && ram[0x1ea]==0xd9);
        /* The shared product returns to the low-JP transfer with the
         * complete enclosing frame still intact. */
        ram[0x1f1]^=1;
        unsigned product_cycles=0;
        assert(theron_v1_native_loaded_entry_step(&rh->bus,&rh->cpu,&product_cycles)==
               THERON_LOADED_ENTRY_INVALID);
        ram[0x1f1]^=1;
        unsigned product_steps=0;
        while(rh->cpu.pc!=0xd9dcu && product_steps++<3000u) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                   THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(product_steps<3000u && rh->cpu.sp==0xe7u &&
               ram[0x1e8]==0 && ram[0x1e9]==0x78 && ram[0x1ea]==0xd9);
        assert(ram[0x1a]==0 && ram[0x1b]==0x19 && ram[0x1c]==0 && ram[0x1d]==0);
        /* Continue from the authenticated product return. */
        assert(rh->cpu.pc==0xd9dcu && rh->cpu.sp==0xe7u);
        ram[0x1e9]^=1; assert(!gr_low_jp_product_return_owns(&rh->bus,&rh->cpu));
        ram[0x1e9]^=1; ram[0x1e8]=3;
        ram[0x1a]=0x12; ram[0x1b]=0x34; ram[0x1c]=0x56; ram[0x1d]=0x78;
        Theron_V1_VdcDevice *dv=calloc(1,sizeof *dv); assert(dv);
        TheronV1VdcDisplayClock dd={0}; TheronV1AdpcmSchedule da={0}; uint8_t ctrl=0;
        theron_v1_vdc_device_init(dv);
        assert(theron_v1_vdc_display_frame_begin(&dd,dv));
        assert(theron_v1_adpcm_schedule_init(&da,44100));
        assert(theron_v1_host_line_clock_bind(&line,&dd,&ctrl,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&da));
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(!route->tia.active && rh->cpu.pc==0xd9e3u && rh->cpu.sp==0xe7u &&
            !memcmp(ram+0x0d,ram+0x1a,4));
        for(unsigned n=0;rh->cpu.pc!=0xd9eeu && n<8;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd9eeu && rh->cpu.sp==0xe8u && rh->cpu.x==3 &&
            ram[0x11]==ram[0x97f+3] && ram[0x12]==ram[0x983+3]);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==
            THERON_BOOT_BRIDGE_STEP && route->remaining==21);
        assert(rh->cpu.pc==0x5abdu && rh->cpu.sp==0xe6u &&
            ram[0x1e7]==0xf0 && ram[0x1e8]==0xd9 &&
            ram[0x1e9]==0x78 && ram[0x1ea]==0xd9);
        /* Division is covered by its own oracle. Exercise the exact
         * post-RTS frame and both quotient cap branches here. */
        rh->cpu.pc=0xd9f1u; rh->cpu.sp=0xe8u; rh->cpu.x=3;
        for(unsigned n=0;rh->cpu.pc!=0xd979u && n<8;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd979u && rh->cpu.sp==0xeau && rh->cpu.a==3);
        rh->cpu.pc=0xd9f1u; rh->cpu.sp=0xe8u; rh->cpu.x=0xff; ram[0x98b]=1;
        for(unsigned n=0;rh->cpu.pc!=0xd98du && rh->cpu.pc!=0xd992u && n<24;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert((rh->cpu.pc==0xd98du || rh->cpu.pc==0xd992u) &&
            rh->cpu.sp==0xeau && rh->cpu.x==0 &&
            ram[0x8b4]==0x19 && ram[0x8b5]==0);
        assert(rh->cpu.pc==0xd98du);
        ram[0x99b]=1; ram[0x9a3]=1;
        unsigned second_steps=0;
        while(rh->cpu.pc!=0xd9bau && second_steps++<20000u) {
            route->remaining=0;
            uint16_t oldpc=rh->cpu.pc;
            TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(route,1000);
            assert(result==THERON_BOOT_BRIDGE_STEP &&
                   (route->remaining || oldpc==0xd9dcu));
        }
        assert(second_steps<20000u && rh->cpu.sp==0xeau &&
            rh->cpu.pc==0xd9bau && ram[0x8b6]==0x19);
        /* The non-product third-coordinate branch stores the $19 cap. */
        rh->cpu.pc=0xd9a1u; rh->cpu.sp=0xeau; rh->cpu.x=0;
        ram[0x99f]=0; ram[0x997]=1; ram[0x9a3]=0; ram[0x99b]=1;
        for(unsigned n=0;rh->cpu.pc!=0xd9bau && n<16u;n++) {
            route->remaining=0;
            assert(theron_v1_native_boot_bridge_step(route,1000)==
                THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xd9bau && ram[0x8b6]==0x19);
        /* $D9BA calls the same low-bank renderer through a second
         * gateway, with the $DAE8 outer return retained. */
        const uint8_t next_frame[]={0x77,0x45,0xe8,0xda,0x77,0x45,0x5c,0xce,
            0x77,0x45,0xa9,0xcc,0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
        memcpy(ram+0x1eb,next_frame,sizeof next_frame);
        rh->bus.mpr[3]=0x6f; rh->bus.mpr[5]=0x70; rh->bus.mpr[6]=0x6a;
        route->startup_far_source=b.startup_far_source; ram[0]=0x68;
        rh->cpu=(TheronV1ColdCpu){.pc=0xd9ba,.sp=0xea,.p=2};
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP &&
            rh->cpu.pc==0xd9bc && rh->cpu.a==4);
        ram[0x1ed]^=1;
        TheronV1SystemIrq1Cpu fc=startup_cpu(rh->cpu);
        StartupBus fb={&rh->bus,false};
        TheronV1HostCpuIrqBus fio={.context=&fb,.read=startup_read,.peek=startup_read,.write=startup_write};
        TheronV1StartupFarEntry fs={0};
        assert(theron_v1_startup_far_entry_step(&route->startup_far_source,&fs,&fc,
            rh->bus.mpr,&fio)==THERON_START_FAR_INVALID);
        ram[0x1ed]^=1;
        for(unsigned n=0;rh->cpu.pc!=0x4e3bu && n<100;n++) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"new far stopped %04x sp %02x phase %u\n",
                rh->cpu.pc,rh->cpu.sp,route->startup_phase);
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(rh->cpu.pc==0x4e3b && rh->cpu.sp==0xe5 && rh->bus.mpr[6]==0x69 &&
            ram[0x8a]==4 && ram[0x8b]==0 && ram[7]==3);
        /* Return through the second outline and the original $4200
         * reverse gateway, using the live scratch state produced by $D9BC. */
        {
            TheronV1ColdCpu saved_cpu=rh->cpu;
            uint8_t saved_ram[8192],saved_mpr[8];
            memcpy(saved_ram,ram,sizeof saved_ram); memcpy(saved_mpr,rh->bus.mpr,8);
            unsigned n=0; rh->cpu.pc=0x4f0e;
            while(rh->cpu.pc!=0x4578 && n++<30) {
                route->remaining=0;
                assert(theron_v1_native_boot_bridge_step(route,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<30 && rh->cpu.sp==0xec && rh->bus.mpr[6]==0x6a && ram[0xd6]==2);
            ram[0x1ef]^=1; unsigned cycles=0;
            assert(!theron_v1_native_game_command_reference_restore_step(
                &rh->bus,&rh->cpu,true,&cycles));
            ram[0x1ef]^=1;
            n=0;
            while(rh->cpu.pc!=0xdae9 && n++<80) {
                route->remaining=0;
                TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
                if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"return stopped %04x sp %02x phase %u\n",
                  rh->cpu.pc,rh->cpu.sp,route->startup_phase);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<80 && rh->cpu.pc==0xdae9 && rh->cpu.sp==0xee &&
                rh->bus.mpr[6]==0x6a && route->startup_phase==START_IDLE);
            /* Exercise both source branches from the real returned frame.
             * The nonempty cases stop before the next far JSR. */
            TheronV1ColdCpu returned= rh->cpu;
            uint8_t returned_ram[8192]; memcpy(returned_ram,ram,sizeof returned_ram);
            unsigned saved_off=2u*8192u+(0xdae9u&8191u);
            cd[saved_off]^=1u;
            assert(!gr_low_jp_outline_resume_step(&rh->bus,&rh->cpu,&cycles));
            cd[saved_off]^=1u;
            for(unsigned mode=0;mode<3;mode++) {
                rh->cpu=returned; memcpy(ram,returned_ram,sizeof returned_ram);
                route->startup_low_jp_resume=true;
                ram[0xba]=mode?1:0; ram[0x9b3]=mode==1?0x80:0;
                ram[0x9bb]=0; ram[0x963]=0; rh->cpu.x=0; n=0;
                uint16_t endpoint=mode?0xdb02u:0xdb31u;
                while(rh->cpu.pc!=endpoint && n++<20) {
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                        THERON_BOOT_BRIDGE_STEP && route->remaining);
                }
                assert(n<20 && rh->cpu.sp==0xee);
                if(mode) assert(rh->cpu.a==0x37 && rh->cpu.x==0x48 &&
                    rh->cpu.y==(mode==1?0x0c:1));
                else {
                    route->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(route,1000)==
                        THERON_BOOT_BRIDGE_STEP && rh->cpu.pc==0xdb33);
                }
            }
            rh->cpu=saved_cpu; memcpy(ram,saved_ram,sizeof saved_ram);
            memcpy(rh->bus.mpr,saved_mpr,8); route->startup_phase=START_IDLE;
            route->startup_low_jp_resume=false; route->startup_low_jp_restore=false; route->startup_play_far=false;
        }
        /* The second outline gateway retains its deeper frame through
         * the bitmap transfer and inline decoder. */
        unsigned draw_cycles=0;
        ram[0x1ed]^=1;
        assert(!theron_v1_startup_4e3b_step(&rh->bus,&rh->cpu,&draw_cycles));
        ram[0x1ed]^=1;
        /* Follow the observed nonzero coordinate branch to its next
         * source-owned dispatch, then exercise the zero-coordinate path. */
        TheronV1ColdCpu outline_cpu=rh->cpu;
        for(unsigned n=0;rh->cpu.pc!=0xba4a && rh->cpu.pc!=0x4f0e && rh->cpu.pc!=0x4ea4 && n<30;n++) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP || !route->remaining)
                fprintf(stderr,"outline stopped %04x sp %02x p %02x mpr6 %02x result %d\n",
                    rh->cpu.pc,rh->cpu.sp,rh->cpu.p,rh->bus.mpr[6],r);
            assert(r==THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0xba4a || rh->cpu.pc==0x4f0e || rh->cpu.pc==0x4ea4);
        if(rh->cpu.pc==0x4ea4) {
            for(unsigned n=0;rh->cpu.pc!=0xb8c3 && n<100;n++) {
                route->remaining=0;
                TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
                if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"second BA stopped %04x sp %02x\n",rh->cpu.pc,rh->cpu.sp);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0xb8c3 && rh->cpu.sp==0xe0 &&
                ram[3]==0x56 && ram[4]==0xba);
            ram[0x1e1]^=1;
            assert(!theron_v1_startup_b8c3_rect_owns(&rh->bus,&rh->cpu));
            ram[0x1e1]^=1;
            for(unsigned n=0;rh->cpu.pc!=0xba76 && n<32;n++) {
                route->remaining=0;
                TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            assert(rh->cpu.pc==0xba76 && rh->cpu.sp==0xe2);
            uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
        }
        rh->cpu=outline_cpu; ram[0x8a]=0;
        for(unsigned n=0;rh->cpu.pc!=0xb92a && n<100;n++) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            assert(r==THERON_BOOT_BRIDGE_STEP);
        }
        assert(rh->cpu.pc==0xb92a && rh->cpu.sp==0xe3 &&
            ram[1]==0x41 && ram[2]==0x4e && ram[3]==0x2a && ram[4]==0xb9);
        /* Resume the gateway with the actual renderer return frame.
         * Drawing itself is independently covered by the renderer tests. */
        memcpy(ram+0x1eb,next_frame,sizeof next_frame);
        ram[0x1e8]=0x6a; ram[0x1e9]=0xc0; ram[0x1ea]=0xd9;
        rh->bus.mpr[6]=0x69;
        rh->cpu=(TheronV1ColdCpu){.pc=0x4622,.sp=0xe7,.p=0};
        for(unsigned n=0;rh->cpu.pc!=0x4578 && n<16;n++) {
            route->remaining=0;
            TheronV1BootBridgeResult r=theron_v1_native_boot_bridge_step(route,1000);
            if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"return stopped %04x sp %02x phase %u\n",
                rh->cpu.pc,rh->cpu.sp,route->startup_phase);
            assert(r==THERON_BOOT_BRIDGE_STEP && route->remaining);
        }
        assert(rh->cpu.pc==0x4578 && rh->cpu.sp==0xec && rh->bus.mpr[6]==0x6a);
        route->remaining=0;
        assert(theron_v1_native_boot_bridge_step(route,1000)==
            THERON_BOOT_BRIDGE_STEP && route->remaining);
        assert(rh->cpu.pc==0x457a);
        free(dv);
        free(route); memcpy(ram,saved_ram,sizeof saved_ram); memcpy(host.bus.mpr,saved_mpr,8);
    }

    {
        uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe); assert(probe);
        TheronV1HostLineClock line={0};
        TheronV1HostAudioClockBridge clock={0};
        TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
        assert(vdc); theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        probe->stage.runtime.host=host;
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
        probe->stage.stage2.host=ph; probe->stage.stage2.audio=&clock;
        probe->phase=BOOT_LOADED; probe->startup_ready=true;
        probe->startup_ground_selected_glyph_far=true;
        probe->startup_far_source.jp=jp; probe->speed=THERON_CPU_CLOCK_HIGH;
        ph->bus.mpr[3]=0x6f; ph->bus.mpr[4]=0x70;
        ph->bus.mpr[5]=0x71; ph->bus.mpr[6]=0x6a;
        const uint8_t outer[]={jp?0x77:0x7d,0x45,jp?0x5c:0x6f,0xce,jp?0x77:0x7d,0x45,
            jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x69,
            jp?0x04:0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1ef,outer,16);
        if(jp) ram[0x1ff]=0x40;
        ram[0]=0x68; ram[1]=jp?0xa2:0xb5; ram[2]=0xda;
        ram[3]=jp?0x3d:0x63; ram[4]=0x5e;
        ram[0x1eb]=0x70; ram[0x1ec]=0x70;
        ram[0x1e4]=jp?0xaa:0x31; ram[0x1e5]=jp?0xa4:0xa3;
        ram[0x1e7]=jp?0x54:0x7a; ram[0x1e8]=0x5e; ram[7]=0;
        ph->cpu=(TheronV1ColdCpu){.pc=jp?0xa2b6:0xa110,.sp=0xe3,.p=0};
        assert(gr_nested_glyph_frame(&ph->bus,jp,0xe6));
        ram[0x1e4]^=1; assert(!gr_nested_glyph_frame(&ph->bus,jp,0xe6)); ram[0x1e4]^=1;
        unsigned n=0;
        while(ph->cpu.pc!=(jp?0xa2dau:0xa123u) && n++<80u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(probe->remaining!=0);
        }
        assert(n<80u && ph->cpu.sp==0xe3 && !probe->startup_ground_selected_glyph_far);
        if(jp) {
            assert(ph->bus.mpr[4]==0x74 && probe->startup_low_jp_resume);
            unsigned k=0;
            while(ph->cpu.pc!=0xa357u && k++<1000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(k<1000u && ph->cpu.sp==0xe1u);
            /* Resume the post-tile caller using the same authentic frame. */
            ph->cpu.pc=0xa2feu; ph->cpu.sp=0xe3u;
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==0xa300u && probe->startup_low_jp_resume);
            ph->cpu.pc=0xa336u; ph->cpu.sp=0xe3u; probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,32)==THERON_BOOT_BRIDGE_STEP);
            assert(!probe->tia.active && ph->cpu.pc==0xa33du &&
                   probe->tia.src==0x2095u && probe->tia.dst==0x2093u &&
                   probe->tia.len==2u);
        } else {
            /* Resume the separately authenticated US row owner at its mapper exit. */
            ph->cpu.pc=0xa156u; ph->cpu.sp=0xe3u; ph->bus.mpr[4]=0x74u;
            probe->startup_low_us_resume=true;
            unsigned k=0;
            while(ph->cpu.pc!=0xa1d3u && k++<1000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(k<1000u && ph->cpu.sp==0xe1u);
            /* The preceding renderer patches the next glyph descriptor. */
            uint8_t descriptor=0;
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdabdu,&descriptor));
            assert(descriptor==0x00u);
            ph->cpu.pc=0xdabau; ph->cpu.sp=0xeeu;
            probe->startup_low_us_resume=true; probe->startup_low_us_next_inline=true;
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==0x5e60u && ph->cpu.sp==0xecu);
            assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdabdu,0x2du));
            ph->cpu.pc=0xdabau; ph->cpu.sp=0xeeu;
            probe->startup_low_us_resume=true; probe->startup_low_us_next_inline=true;
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==0x5e60u && ph->cpu.sp==0xecu);
            assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdabdu,descriptor));
        }
        free(vdc); free(probe); memcpy(ram,saved,sizeof saved);
    }
    if (!jp) {
      {
        /* Low-US list after the second glyph wrapper. Both the return
         * character and ordinary glyph exercise the actual bridge. */
        uint8_t saved[8192]; memcpy(saved,ram,sizeof saved);
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe); assert(probe);
        TheronV1HostLineClock line={0};
        TheronV1HostAudioClockBridge clock={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1VdcDisplayClock display={0};
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
        assert(vdc); theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        probe->stage.runtime.host=host;
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
        probe->stage.stage2.host=ph; probe->stage.stage2.audio=&clock;
        probe->phase=BOOT_LOADED; probe->startup_ready=true;
        probe->startup_low_us_resume=true; probe->startup_low_us_advanced=true;
        probe->speed=THERON_CPU_CLOCK_HIGH;
        ph->bus.mpr[3]=0x6f; ph->bus.mpr[5]=0x71; ph->bus.mpr[6]=0x6a;
        const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
            0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1ef,outer,16);
        ram[0]=0x68; ram[1]=0xb5; ram[2]=0xda; ram[3]=0x63; ram[4]=0x5e;
        ram[0x1eb]=0x70; ram[0x1e7]=0x77; ram[0x1e8]=0x5e;
        ram[0x99]=0; ram[0x9a]=0x21;
        /* The second glyph's inline return can land on the branch at DAC1.
         * Verify the actual bridge and reject a damaged source opcode. */
        ph->cpu=(TheronV1ColdCpu){.pc=0xdac1,.sp=0xee,.p=0x02,.a=0,.x=5};
        ph->bus.mpr[5]=0x70;
        uint8_t opcode=0;
        assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdac1,&opcode) && opcode==0x80);
        assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdac1,0xea));
        unsigned cycles=0;
        assert(!theron_v1_startup_da95_step(&ph->bus,&ph->cpu,&cycles));
        assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdac1,opcode));
        probe->startup_low_us_next_inline=true;
        probe->remaining=0;
        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(ph->cpu.pc==0xdaf1 && ph->cpu.sp==0xee && ph->cpu.p==0x02 &&
               ph->cpu.a==0 && ph->cpu.x==5 && probe->remaining==12 &&
               probe->startup_low_us_resume && !probe->startup_low_us_next_inline);
        /* Exercise both branches through the public bridge. */
        uint8_t old_b9=ram[0xb9],old_bb=ram[0xbb];
        for(unsigned active=0;active<2;active++) {
            ram[0xb9]=active?2u:0u; ram[0xbb]=0x47;
            ph->cpu=(TheronV1ColdCpu){.pc=0xdaf1,.sp=0xee,.p=0};
            probe->startup_low_us_resume=true;
            unsigned n=0;
            while(ph->cpu.pc!=0xdb44u && ph->cpu.pc!=0xd974u && n++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining!=0);
            }
            assert(n<8u && probe->startup_low_us_resume);
            assert(ph->cpu.pc==(active?0xd974u:0xdb44u));
            assert(ph->cpu.sp==(active?0xecu:0xeeu));
            if(active) {
                assert(ph->cpu.x==0x47 && ram[0x1ed]==0xfb && ram[0x1ee]==0xda);
            }
        }
        uint8_t before_bat[8192]; memcpy(before_bat,ram,sizeof before_bat);
        /* The far gateway authenticates the full original Track02 source. */
        probe->startup_far_source=b.startup_far_source;
        /* Live US second outline frame at $4E7A. The original trace
         * retains the extra $D9D3/$457D caller below the far frame. */
        {
            uint8_t saved_mpr[8]; memcpy(saved_mpr,ph->bus.mpr,8);
            TheronV1ColdCpu saved_cpu=ph->cpu;
            uint8_t frame[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,0xda,
                0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,
                0x46,0x69,0x07,0x42,0x3f,0x40};
            memcpy(ram+0x1e6,frame,sizeof frame);
            ph->bus.mpr[3]=0x6f; ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x69;
            ph->cpu=(TheronV1ColdCpu){.pc=0x4e7a,.sp=0xe5,.p=0x11,.a=1,.x=0,.y=4};
            probe->startup_low_us_resume=false;
            assert(theron_v1_startup_4e44_post_owns(&ph->bus,&ph->cpu));
            ram[0x1e9]^=1;
            assert(!theron_v1_startup_4e44_post_owns(&ph->bus,&ph->cpu));
            ram[0x1e9]^=1;
            /* The live cold trace saved a null previous $01/$02. */
            ram[1]=0; ram[2]=0;
            uint8_t transfer_src[21]; memcpy(transfer_src,ram+0xa7,21);
            unsigned n=0;
            while(ph->cpu.pc!=0x5983u && n++<1000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<1000u && ph->cpu.sp==0xe1u && ram[0x1e2]==0xd8 &&
                ram[0x1e3]==0xba && !memcmp(ram+0xf09,transfer_src,21));
            assert(theron_v1_startup_4e44_inline_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            assert(!theron_v1_startup_4e44_inline_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            n=0;
            while(ph->cpu.pc!=0xb946u && n++<100u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<100u && ph->cpu.sp==0xe0 && ram[1]==0xab && ram[2]==0x4e &&
                ram[3]==0xd9 && ram[4]==0xba && ram[0x1e1]==0xf6 && ram[0x1e2]==0xba &&
                ram[0x1e4]==0 && ram[0x1e5]==0);
            /* The inline dispatch consumed $4EAB. The rectangle now
             * returns to $BAF7 with PHY's saved Y above the live far frame. */
            assert(theron_v1_startup_4e44_rect_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_4e44_rect_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            n=0;
            while(ph->cpu.pc!=0xbaf7u && n++<40u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<40u && ph->cpu.sp==0xe2u && ram[0x1e3]==ph->cpu.y);
            assert(theron_v1_startup_baf7_owns(&ph->bus,&ph->cpu));
            ram[0xaf]=(uint8_t)(ram[0xb1]+1u);
            n=0;
            while(ph->cpu.pc!=0xbb42u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<20u && ph->cpu.sp==0xe0u && ram[0x1e1]==0x08 && ram[0x1e2]==0xbb);
            assert(theron_v1_startup_bb42_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bb42_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            n=0;
            while(ph->cpu.pc!=0xb962u && n++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<8u && ph->cpu.sp==0xdeu && ram[0x1df]==0x4a && ram[0x1e0]==0xbb &&
                ram[0x1e1]==0x08 && ram[0x1e2]==0xbb);
            assert(theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            /* Force nonempty dimensions in the live frame to exercise
             * both nested pointer calls and clocked row copies. */
            ram[0xba]=8; ram[0xbb]=8;
            n=0; bool first_copy=false, second_copy=false;
            while(ph->cpu.pc!=0xbb4bu && n++<200u) {
                first_copy |= ph->cpu.pc==0xb97bu;
                second_copy |= ph->cpu.pc==0xb98fu;
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining || probe->tia.active==false);
            }
            assert(n<200u && ph->cpu.sp==0xe0u && first_copy && second_copy);
            assert(theron_v1_startup_bb4b_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bb4b_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            n=0;
            while(ph->cpu.pc!=0xbb68u && n++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<8u && ph->cpu.sp==0xdeu && ram[0x1df]==0x51 && ram[0x1e0]==0xbb);
            assert(theron_v1_startup_bb68_owns(&ph->bus,&ph->cpu));
            ram[0x1df]^=1;
            assert(!theron_v1_startup_bb68_owns(&ph->bus,&ph->cpu));
            ram[0x1df]^=1;
            assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
                &probe->game.scene_main_source));
            n=0;
            while(ph->cpu.pc!=0xbb52u && n++<300u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<300u && ph->cpu.sp==0xe0u);
            assert(theron_v1_startup_bb52_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bb52_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            /* A nonempty next segment calls the pointer stride helper. */
            ram[0xb9]=16; ram[0xbb]=0; n=0; bool stride=false;
            while(ph->cpu.pc!=0xbb50u && n++<30u) {
                stride |= ph->cpu.pc==0xb93au;
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<30u && stride && ph->cpu.sp==0xe0u);
            ph->cpu.pc=0xbb52; ram[0xb9]=0; ram[0xbb]=1; n=0;
            while(ph->cpu.pc!=0xbb09u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<20u && ph->cpu.sp==0xe2u);
            assert(theron_v1_startup_bb09_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bb09_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            /* Equality skips the remaining horizontal and vertical calls. */
            ram[0xae]=7; ram[0xb0]=7; n=0;
            while(ph->cpu.pc!=0xbadbu && n++<10u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<10u && ph->cpu.sp==0xe3u);
            assert(theron_v1_startup_bad9_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; assert(!theron_v1_startup_bad9_owns(&ph->bus,&ph->cpu)); ram[0x1e6]^=1;
            uint8_t resume_ram[8192]; memcpy(resume_ram,ram,sizeof resume_ram);
            TheronV1ColdCpu resume_cpu=ph->cpu;
            n=0;
            while(ph->cpu.pc!=0xb946u && ph->cpu.pc!=0xbb37u && n++<30u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<30u);
            memcpy(ram,resume_ram,sizeof resume_ram); ph->cpu=resume_cpu;
            /* The real inline stream ends at $4EB8, after four records.
             * Start at the final record boundary and follow the sentinel. */
            ph->cpu.y=0x0d; n=0;
            while(ph->cpu.pc!=0xbb37u && n++<10u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<10u && ph->cpu.sp==0xe3u && ph->cpu.y==0x0eu);
            assert(theron_v1_startup_bb37_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; assert(!theron_v1_startup_bb37_owns(&ph->bus,&ph->cpu)); ram[0x1e6]^=1;
            uint8_t copy[21]; memcpy(copy,ram+0xf09,sizeof copy); n=0;
            while(ph->cpu.pc!=0x59a5u && n++<10u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<10u && ph->cpu.sp==0xe3u && ph->cpu.a==0x0eu &&
                !memcmp(copy,ram+0xa7,sizeof copy));
            assert(theron_v1_startup_4e44_jump_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; assert(!theron_v1_startup_4e44_jump_owns(&ph->bus,&ph->cpu)); ram[0x1e6]^=1;
            n=0;
            while(ph->cpu.pc!=0x4eb9u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<20u && ph->cpu.sp==0xe5u && ram[1]==0 && ram[2]==0 &&
                ram[3]==0xb9 && ram[4]==0x4e);
            uint8_t prior_mpr4=ph->bus.mpr[4],prior_4f3b;
            ph->bus.mpr[4]=0x70;
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f3b,&prior_4f3b));
            assert(theron_v1_startup_4eb9_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; assert(!theron_v1_startup_4eb9_owns(&ph->bus,&ph->cpu)); ram[0x1e6]^=1;
            ram[0x8b]=3; ram[0xb4+0x800]=0x42;
            const unsigned expected_cycles[]={4,5,5,2,5,8};
            const uint16_t expected_pc[]={0x4ebb,0x4ebe,0x4ec1,0x4ec3,0x4ec6,0x4f16};
            for(unsigned k=0;k<6;k++) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==expected_pc[k] && probe->remaining==expected_cycles[k]*3u);
            }
            assert(ph->cpu.sp==0xe3 && ram[0x1e4]==0xc7 && ram[0x1e5]==0x4e &&
                ph->cpu.a==0x42 && ph->cpu.x==0x34);
            assert(theron_v1_startup_4f16_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1; assert(!theron_v1_startup_4f16_owns(&ph->bus,&ph->cpu)); ram[0x1e4]^=1;
            uint8_t old_desc[14];
            for(unsigned k=0;k<14;k++)
                assert(theron_v1_scene_cold_bus_read(&ph->bus,(uint16_t)(0x4f33+k),&old_desc[k]));
            const unsigned helper_cycles[]={5,5,5,2,2,2,5,2,2,5,5};
            const uint16_t helper_pc[]={0x4f19,0x4f1c,0x4f1f,0x4f21,0x4f22,0x4f24,
                0x4f27,0x4f29,0x4f2a,0x4f2d,0x4f30};
            for(unsigned k=0;k<11;k++) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==helper_pc[k] && probe->remaining==helper_cycles[k]*3u);
            }
            uint8_t v;
            assert(ph->cpu.sp==0xe3 && ph->cpu.a==0xd7);
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f3c,&v) && v==0x34);
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f3d,&v) && v==0xd9);
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f3f,&v) && v==0x42);
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f37,&v) && v==0xd7);
            assert(theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
            ram[0]=0x68;
            const unsigned gate_cycles[]={7,2,7,3,3,2,4,5,4,4,7,4};
            const uint16_t gate_pc[]={0x48ae,0x48b0,0x4501,0x4502,0x4503,0x4504,
                0x4506,0x4508,0x4509,0x450a,0x48b3,0xb9a3};
            for(unsigned k=0;k<12;k++) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==gate_pc[k] && probe->remaining==gate_cycles[k]*3u);
                if(k==0) {
                    ram[0x1e2]^=1; assert(!theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu)); ram[0x1e2]^=1;
                }
            }
            assert(ph->cpu.sp==0xe1 && ph->bus.mpr[5]==0x70 &&
                ram[0x1e2]==0x32 && ram[0x1e3]==0x4f);
            assert(theron_v1_startup_row_bitmap_owns(&ph->bus,&ph->cpu,false));
            ram[0x1e4]^=1; assert(!theron_v1_startup_row_bitmap_owns(&ph->bus,&ph->cpu,false)); ram[0x1e4]^=1;
            uint8_t expected_row[21]; memcpy(expected_row,ram+0xa7,21);
            n=0;
            while(ph->cpu.pc!=0xb9adu && n++<200u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<200u && !probe->tia.active && !memcmp(ram+0xf09,expected_row,21));
            assert(ram[1]==0x32 && ram[2]==0x4f);
            assert(theron_v1_startup_4e44_body_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1; assert(!theron_v1_startup_4e44_body_owns(&ph->bus,&ph->cpu)); ram[0x1e4]^=1;
            n=0;
            while(ph->cpu.pc!=0xb946u && n++<30u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<30u && ph->cpu.sp==0xdf && ram[0x1e0]==0xc8 && ram[0x1e1]==0xb9);
            assert(theron_v1_startup_4e44_rect_owns(&ph->bus,&ph->cpu));
            n=0;
            while(ph->cpu.pc!=0xb9c9u && n++<40u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<40u && ph->cpu.sp==0xe1);
            assert(theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1; assert(!theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu)); ram[0x1e4]^=1;
            n=0;
            while(ph->cpu.pc!=0xb9dcu && n++<6000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<6000u && ph->cpu.sp==0xe1 && !probe->tia.active);
            assert(theron_v1_startup_4e44_outline_pixel_frame(&ph->bus));
            assert(theron_v1_selected_pixel_read(raw,(size_t)len,md5,&probe->startup_pixel_source));
            assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,&probe->startup_bitmap_source));
            assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,&probe->startup_rect_source));
            n=0;
            while(ph->cpu.pc!=0xb9deu && n++<6000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<6000u && ph->cpu.sp==0xe1 && !probe->tia.active);
            /* The restored inline pointer advances by six bytes before
             * the indirect jump back into the second outline. */
            n=0;
            while(ph->cpu.pc!=0x4f38u && n++<200000u) {
                if(ph->cpu.pc==0xba08u) {
                    /* The live strict trace reaches the zero-size exit with
                     * the second-outline frame, not the older $4E46 caller. */
                    TheronV1ColdCpu live=ph->cpu;
                    live.sp=0xe1; live.p=0x13; live.a=0; live.x=1; live.y=5;
                    TheronV1NativeLoadedTia transfer={0};
                    assert(ram[0x1e4]==0xc7 && ram[0x1e5]==0x4e);
                    ram[0x1e4]^=1;
                    assert(!theron_v1_selected_bitmap_zero_begin(
                        &probe->startup_bitmap_source,&transfer,&ph->bus,&live,3));
                    ram[0x1e4]^=1;
                    assert(theron_v1_selected_bitmap_zero_begin(
                        &probe->startup_bitmap_source,&transfer,&ph->bus,&live,3));
                    assert(transfer.active && transfer.len==21);
                }
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<200000u && ph->cpu.sp==0xe3u && !probe->tia.active);
            /* The second outline calls the same mapper with a distinct
             * inline return address. */
            assert(theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
            n=0;
            while(ph->cpu.pc!=0xb9a3u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                if(n==1u) {
                    assert(ph->cpu.pc==0x48aeu && ph->cpu.sp==0xe1u &&
                        ram[0x1e2]==0x3a && ram[0x1e3]==0x4f);
                    ram[0x1e2]^=1;
                    assert(!theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
                    ram[0x1e2]^=1;
                }
            }
            assert(n<20u && ph->cpu.sp==0xe1u &&
                ph->bus.mpr[5]==0x70 && ram[0x1e2]==0x3a && ram[0x1e3]==0x4f);

            /* The second descriptor reuses the row writer and inline
             * trampoline with $4F3A above the saved far frame. */
            n=0;
            while(ph->cpu.pc!=0xb9dcu && n++<6000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<6000u && ph->cpu.sp==0xe1u && ram[1]==0x3a && ram[2]==0x4f);
            n=0;
            while(ph->cpu.pc!=0x4f40u && n++<200000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<200000u && ph->cpu.sp==0xe3u && !probe->tia.active);
            /* $4F40 returns from the second descriptor to the outer
             * outline, which loads the next coordinates and BSRs $4F16. */
            assert(theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            assert(!theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            n=0;
            while(ph->cpu.pc!=0x4f16u && n++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n==4u && ph->cpu.sp==0xe3u && ph->cpu.x==0x3a &&
                ram[0x1e4]==0xce && ram[0x1e5]==0x4e);

            /* The second BSR retains $4ECE above the original far
             * frame while both bitmap descriptors execute again. */
            assert(theron_v1_startup_4f16_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            assert(!theron_v1_startup_4f16_owns(&ph->bus,&ph->cpu));
            ram[0x1e4]^=1;
            n=0;
            while(ph->cpu.pc!=0x4ecfu && n++<500000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<500000u && ph->cpu.sp==0xe5u && !probe->tia.active);
            for(unsigned k=0;k<14;k++)
                assert(theron_v1_scene_cold_bus_write(&ph->bus,(uint16_t)(0x4f33+k),old_desc[k]));
            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x4f3b,prior_4f3b));
            ph->bus.mpr[4]=prior_mpr4;
            memcpy(ram,resume_ram,sizeof resume_ram); ph->cpu=resume_cpu;
            /* The unequal branch makes the second horizontal call. */
            ph->cpu.pc=0xbb09; ph->cpu.sp=0xe2; ram[0xae]=8; ram[0xb0]=7; n=0;
            while(ph->cpu.pc!=0xbb42u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<20u && ph->cpu.sp==0xe0u && ram[0x1e1]==0x16 && ram[0x1e2]==0xbb);
            assert(theron_v1_startup_bb42_owns(&ph->bus,&ph->cpu));
            /* Complete the second horizontal call and enter the vertical
             * writer using the same real outline frame. */
            n=0;
            while(ph->cpu.pc!=0xbbe0u && n++<600u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<600u && ph->cpu.sp==0xe0u && ram[0x1e1]==0x24 && ram[0x1e2]==0xbb);
            assert(theron_v1_startup_bbe0_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bbe0_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; n=0;
            while(ph->cpu.pc!=0xbc09u && n++<300u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<300u && ph->cpu.sp==0xdeu && ram[0x1df]==0xea && ram[0x1e0]==0xbb);
            assert(theron_v1_startup_bc09_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1;
            assert(!theron_v1_startup_bc09_owns(&ph->bus,&ph->cpu));
            ram[0x1e6]^=1; n=0;
            while(ph->cpu.pc!=0xbbebu && n++<100000u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<100000u && ph->cpu.sp==0xe0u);
            memcpy(ram,before_bat,sizeof before_bat);
            memcpy(ph->bus.mpr,saved_mpr,8); ph->cpu=saved_cpu;
            probe->startup_low_us_resume=true;
        }
        /* The low-US size loop calls three distinct inline descriptors.
         * Run their real gateway and restore through the public bridge. */
        for(unsigned k=0;k<3;k++) {
            memcpy(ram+0x1ef,outer,16);
            ram[0]=0x68; ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
            ph->bus.mpr[6]=0x6a;
            uint16_t call=k==0?0xdb15u:k==1?0xdb38u:0xdb3fu;
            uint16_t target=k==2?0xd13fu:0x4a99u;
            ph->cpu=(TheronV1ColdCpu){.pc=call,.sp=0xee,.p=0};
            probe->startup_low_us_resume=true;
            probe->startup_low_us_restore=false;
            probe->startup_phase=START_IDLE;
            unsigned n=0;
            while(ph->cpu.pc!=target && n++<80u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<80u && ph->cpu.sp==0xe9 && probe->startup_low_us_restore &&
                ph->bus.mpr[6]==(k==2?0x6c:0x6a));
            /* The selected callee executes through its next source call.
             * The subsequent callee is not owned by this bounded adapter. */
            assert(probe->startup_low_us_draw_active);
            TheronV1ColdCpu at_target=ph->cpu;
            uint8_t target_ram[8192], old_mpr5=ph->bus.mpr[5], operands[2];
            memcpy(target_ram,ram,sizeof target_ram);
            assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4aac,&operands[0]) &&
                   theron_v1_scene_cold_bus_read(&ph->bus,0x4aad,&operands[1]));
            unsigned j=0;
            while(ph->cpu.pc!=(k==2?0x4540u:0xbacdu) && j++<40u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(j<40u && ph->cpu.sp==0xe7u);
            if(k==2) {
                assert(ram[0x1e8]==0x41 && ram[0x1e9]==0xd1);
                unsigned m=0;
                while(ph->cpu.pc!=0xd143u && m++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<100 && ph->cpu.sp==0xe7 &&
                    probe->startup_low_us_draw_active);
                /* The four live table fields and BSR follow the inline helper. */
                uint8_t expected[4];
                for(unsigned q=0;q<4;q++)
                    assert(lub_r(&ph->bus,(uint16_t)(0x2978u+4u*q+ph->cpu.x),&expected[q]));
                m=0;
                while(ph->cpu.pc!=0xd1a2u && m++<20u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<20 && ph->cpu.sp==0xe5 && probe->startup_low_us_draw_active &&
                    ram[0x1e6]==0x5c && ram[0x1e7]==0xd1 && ram[0xbb]==ph->cpu.x &&
                    !memcmp(ram+0x8a,expected,4));
                /* The next inline helper must consume its own descriptor
                 * without disturbing the BSR or outer far frame. */
                m=0;
                while(ph->cpu.pc!=0xd1aau && m++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<100 && ph->cpu.sp==0xe3 && probe->startup_low_us_draw_active &&
                    ram[0x1e6]==0x5c && ram[0x1e7]==0xd1 &&
                    ram[0x1e8]==0x7d && ram[0x1e9]==0x45);
                m=0;
                while(ph->cpu.pc!=0xd1c9u && m++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                uint8_t operands_us[4];
                assert(lub_r(&ph->bus,0xd1eb,&operands_us[0]) &&
                    lub_r(&ph->bus,0xd1ec,&operands_us[1]) &&
                    lub_r(&ph->bus,0xd1d1,&operands_us[2]) &&
                    lub_r(&ph->bus,0xd1d2,&operands_us[3]));
                assert(m<100 && ph->cpu.sp==0xe3 && probe->startup_low_us_draw_active &&
                    !probe->tia.active && ram[0xba]==ram[0x8c] && ram[0xbb]==ram[0x8d] &&
                    operands_us[0]==0x37 && operands_us[1]==0x72 &&
                    operands_us[2]==0x49 && operands_us[3]==0x72);
                m=0;
                while(ph->cpu.pc!=0xd0eau && m++<20u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<20 && ph->cpu.sp==0xdf && probe->startup_low_us_draw_active &&
                    ram[0x1e0]==0xe7 && ram[0x1e1]==0xd1 &&
                    ram[0x1e2]==0xcd && ram[0x1e3]==0xd1 &&
                    ram[0x1e4]==0x7d && ram[0x1e5]==0x45);
                m=0;
                while(probe->startup_low_us_draw_active && m++<1000u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<1000 && (ph->cpu.pc==0x5a76u || ph->cpu.pc==0x5e60u));
                if(ph->cpu.pc==0x5a76u)
                    assert(ph->cpu.sp==0xdb && ram[0x1dc]==0x2c && ram[0x1dd]==0xd1);
                if(ph->cpu.pc==0x5a76u) {
                    unsigned divisions=0;
                    while(ph->cpu.pc!=0xd12du && divisions++<2000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(divisions<2000 && ph->cpu.sp==0xdd && probe->startup_low_us_draw_active);
                }
                m=0;
                while(ph->cpu.pc!=0x5e60u && m++<1000u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<1000 && ph->cpu.sp==0xdf && !probe->startup_low_us_draw_active &&
                    ram[0x1e0]==0xea && ram[0x1e1]==0xd1 &&
                    ram[0x1e2]==0xcd && ram[0x1e3]==0xd1 &&
                    ram[0x1e4]==0x7d && ram[0x1e5]==0x45);
                uint8_t old01=ram[1], old02=ram[2];
                m=0;
                while(ph->cpu.pc!=0x5e63u && m++<50u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<50 && ph->cpu.sp==0xdf && ram[1]==0xea && ram[2]==0xd1 &&
                    ram[3]==0x63 && ram[4]==0x5e &&
                    ram[0x1e0]==old01 && ram[0x1e1]==old02);
                m=0;
                while(ph->cpu.pc!=0xa30au && m++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<100 && ph->cpu.sp==0xd9 && ph->bus.mpr[5]==0x71 &&
                    ram[0x1da]==0x77 && ram[0x1db]==0x5e);
                m=0;
                while(ph->cpu.pc!=0x5e78u && m++<100000u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(m<100000 && ph->cpu.sp==0xdb && ph->bus.mpr[5]==0x71);

            }
            else assert(ph->bus.mpr[5]==0x70 && ram[0x1e8]==0xab && ram[0x1e9]==0x4a);
            memcpy(ram,target_ram,sizeof target_ram);
            assert(theron_v1_scene_cold_bus_set_mpr(&ph->bus,5,old_mpr5));
            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x4aac,operands[0]) &&
                   theron_v1_scene_cold_bus_write(&ph->bus,0x4aad,operands[1]));
            ph->cpu=at_target;
            /* The callee's RTS is the next independent owner. */
            ph->cpu.pc=0x4628; ph->cpu.sp=0xeb;
        probe->startup_phase=START_IDLE; /* fixture completed wait and target RTS */
            n=0;
            while(ph->cpu.pc!=call+5u && n++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<8u && ph->cpu.sp==0xee && ph->bus.mpr[6]==0x6a &&
                probe->startup_low_us_resume && !probe->startup_low_us_restore);
        }
        memcpy(ram,before_bat,sizeof before_bat);
        /* Compose the selected low-US JSR, inline copy and BAT prefix. */
        ph->bus.mpr[5]=0x70;
        for(unsigned pass=0;pass<2;pass++) {
            ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
            ram[0xbb]=0x47; ram[0x978+0x47]=0;
            ram[0x97c+0x47]=(uint8_t)pass;
            ph->cpu=(TheronV1ColdCpu){.pc=0xd974,.sp=0xec,.p=0,.x=0x47};
            probe->startup_low_us_resume=true;
            unsigned n=0;
            while(ph->cpu.pc!=0xd989u && ph->cpu.pc!=0xd98fu && n++<100u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining!=0);
            }
            assert(n<100u && ph->cpu.pc==(pass?0xd989u:0xd98fu) &&
                   ph->cpu.sp==0xea && probe->startup_low_us_resume);
            assert(ram[0x1eb]==0x7d && ram[0x1ec]==0x45 &&
                   ram[0x1ed]==0xfb && ram[0x1ee]==0xda);
        }
        /* Continue both branches through the selected size calculation.
         * The next JSR or inline helper remains a distinct owner. */
        for(unsigned pass=0;pass<4;pass++) {
            memcpy(ram,before_bat,sizeof before_bat);
            ram[0x1ed]=0xfb; ram[0x1ee]=0xda;
            ram[0xbb]=0x47;
            ram[0x978+0x47]=0; ram[0x97c+0x47]=(pass==0);
            ram[0x988+0x47]=(pass==1);
            ram[0x98c+0x47]=0;
            ram[0x998+0x47]=(pass==2);
            ram[0x99c+0x47]=0;
            ram[0x9a0+0x47]=(pass==2);
            ram[0x9a4+0x47]=0;
            ph->cpu=(TheronV1ColdCpu){.pc=0xd974,.sp=0xec,.p=0,.x=0x47};
            probe->startup_low_us_resume=true;
            unsigned n=0;
            while(ph->cpu.pc!=0xd9cfu && ph->cpu.pc!=0xd9ecu && n++<120u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining);
            }
            assert(n<120u && ph->cpu.pc==(pass==3?0xd9cfu:0xd9ecu));
            assert(ph->cpu.sp==(pass==3?0xeau:0xe7u) && probe->startup_low_us_resume);
            if(pass!=3) {
                uint16_t ret=pass==0?0xd98bu:pass==1?0xd9a1u:0xd9c9u;
                assert(ram[0x1e9]==(uint8_t)ret && ram[0x1ea]==(uint8_t)(ret>>8));
            }
            if(pass==3) {
                probe->startup_far=(TheronV1StartupFarEntry){0};
                probe->startup_phase=START_IDLE;
                probe->startup_ground_selected_glyph_far=false;
            }
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==(pass==3?0x45e3u:0x59bbu) &&
                   ph->cpu.sp==(pass==3?0xe8u:0xe5u) &&
                   !probe->startup_low_us_resume && probe->remaining==21u);
            if(pass==3) {
                assert(probe->startup_phase==START_FAR);
                unsigned far_steps=0;
                while(ph->cpu.pc!=0x4e31u && far_steps++<60u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(probe->remaining);
                }
                assert(far_steps<60u && ph->cpu.sp==0xe5u && ph->bus.mpr[6]==0x6au &&
                       probe->startup_phase==START_IDLE);
            }
            if(pass!=3) {
                assert(lub_product_frame(&ph->bus,ph->cpu.sp));
                ram[0x1e6]^=1; assert(!lub_product_frame(&ph->bus,ph->cpu.sp)); ram[0x1e6]^=1;
                unsigned k=0;
                while(ph->cpu.pc!=0xd9efu && k++<10000u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(k<10000u && ph->cpu.sp==0xe7u);
                /* Check the post-product call frame using the real source.
                 * The transfer is clocked separately from the instruction owner. */
                assert(lub_post_product_frame(&ph->bus));
                TheronV1NativeLoadedTia transfer={0};
                assert(lub_post_product_tii(&transfer,&ph->bus,&ph->cpu,3));
                assert(transfer.src==0x201a && transfer.dst==0x200d &&
                       transfer.len==4 && transfer.mode==3);
                uint8_t bytes[4]; memcpy(bytes,ram+0x1a,4);
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(!probe->tia.active && ph->cpu.pc==0xd9f6u &&
                       !memcmp(ram+0x0d,bytes,4));
                unsigned npost=0;
                while(ph->cpu.pc!=0x5abfu && npost++<12u) {
                    unsigned cpost=0;
                    assert(lub_post_product_step(&ph->bus,&ph->cpu,&cpost) && cpost);
                }
                assert(npost<12u && ph->cpu.sp==0xe6u &&
                       ram[0x1e7]==0x03 && ram[0x1e8]==0xda);
                /* The divide returns to $DA04 with the BSR frame live.
                 * Check both the clamp and non-clamp branches. */
                for(unsigned q=0;q<2;q++) {
                    ph->cpu.pc=0xda04u; ph->cpu.sp=0xe8u; ph->cpu.x=q?0x1au:0x19u;
                    unsigned kpost=0;
                    while(ph->cpu.pc!=0xd98cu && ph->cpu.pc!=0xd9a2u &&
                          ph->cpu.pc!=0xd9cau && kpost++<12u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(kpost<12u && ph->cpu.sp==0xeau && ph->cpu.a==0x19u &&
                           ph->cpu.x==0x47u && probe->startup_low_us_resume);
                }
            }
        }
        memcpy(ram,before_bat,sizeof before_bat);
        ram[0xb9]=old_b9; ram[0xbb]=old_bb;
        ph->bus.mpr[5]=0x71;

        for(unsigned empty=0;empty<2;empty++) {
            ram[0x100]=empty?0:0x41;
            ph->cpu=(TheronV1ColdCpu){.pc=0xa31c,.sp=0xe6,.p=0};
            probe->startup_low_us_resume=true; probe->startup_low_us_advanced=true;
            unsigned n=0;
            while(ph->cpu.pc!=0xa110u && ph->cpu.pc!=0x5e78u && n++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->remaining!=0);
            }
            assert(n<20u && ph->cpu.pc==(empty?0x5e78u:0xa110u));
            assert(ph->cpu.sp==(empty?0xe8u:0xe3u));
        }
        free(vdc); free(probe); memcpy(ram,saved,sizeof saved);
      }

        /* Actual low US bitmap, $DA8E -> $5D99 -> $DDB3 ->
         * $4628 -> $5D9E -> $DA91, using the original mapped banks. */
        uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe);
        assert(probe);
        probe->stage.runtime.host=host;
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
        probe->stage.stage2.host=ph;
        ph->bound=true;
        TheronV1HostLineClock line={0};
        TheronV1HostAudioClockBridge clock={0};
        TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); uint8_t control=0;
        assert(vdc); theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        probe->stage.stage2.audio=&clock;
        probe->stage.stage2.bound=true;
        probe->phase=BOOT_LOADED; probe->startup_ready=true;
        probe->startup_far_source=b.startup_far_source;
        assert(theron_v1_startup_glyph_target_read(raw,(size_t)len,md5,
            &probe->startup_glyph_target_source));
        probe->speed=THERON_CPU_CLOCK_HIGH;
        ph->bus.mpr[3]=0x6f; ph->bus.mpr[4]=0x70;
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6a;
        const uint8_t outer[]={0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,
            0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        ram[0]=0x68; memcpy(ram+0x1ef,outer,sizeof outer);
        ph->cpu=(TheronV1ColdCpu){.pc=0xda8e,.sp=0xee,.p=0x81,.a=0,.x=0,.y=0xb0};
        unsigned cycles=0,n=0;
        probe->startup_low_us_resume=true;
        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(!probe->startup_low_us_resume && probe->startup_low_jp_deep &&
               probe->startup_phase==START_FAR && probe->remaining==21);
        assert(ph->cpu.pc==0x5d99 && ph->cpu.sp==0xec &&
               ram[0x1ed]==0x90 && ram[0x1ee]==0xda);
        assert(theron_v1_startup_low_us_frame(&ph->bus,ph->cpu.sp,0));
        ram[0x1ed]^=1;
        assert(!theron_v1_startup_low_us_frame(&ph->bus,ph->cpu.sp,0));
        ram[0x1ed]^=1;
        TheronV1BootBridgeResult result=THERON_BOOT_BRIDGE_ERROR;
        while(probe->startup_phase==START_FAR && n++<100u) {
            probe->remaining=0;
            assert(step_startup_scene(probe,&result) && result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<100 && ph->cpu.pc==0xddb3 && ph->cpu.sp==0xe7 && ph->bus.mpr[6]==0x6e);
        TheronV1StartupDdb3Result dr; n=0;
        do {
            dr=theron_v1_startup_ddb3_step(&ph->bus,&ph->cpu,&cycles,false);
            assert(dr!=THERON_DDB3_INVALID && ++n<2000u);
        } while(dr!=THERON_DDB3_RETURN);
        assert(ph->cpu.pc==0x4628 && ph->cpu.sp==0xe9);
        probe->startup_phase=START_RESTORE; n=0;
        while(probe->startup_phase==START_RESTORE && n++<20u) {
            probe->remaining=0;
            assert(step_startup_scene(probe,&result) && result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<20 && ph->cpu.pc==0x5d9e && ph->cpu.sp==0xec && ph->bus.mpr[6]==0x6a);
        probe->remaining=0;
        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(!probe->startup_low_jp_deep && probe->startup_low_us_resume &&
               probe->remaining==21 && ph->cpu.pc==0xda91 && ph->cpu.sp==0xee);
        TheronV1ColdCpu resumed=ph->cpu;
        for(unsigned zero=0;zero<2;zero++) {
            ph->cpu=resumed; ram[0xba]=zero?0:1;
            assert(theron_v1_startup_da91_step(&ph->bus,&ph->cpu,&cycles) && cycles==4);
            assert(theron_v1_startup_da91_step(&ph->bus,&ph->cpu,&cycles) && cycles==(zero?4u:2u));
            assert(ph->cpu.pc==(zero?0xdac3u:0xda95u));
            ram[9]=0x40; ram[0x7a1]=0x37;
            ram[0x8a]=0x34; ram[0x8b]=0x12; ram[0x8c]=0x78; ram[0x8d]=0x56;
            unsigned steps=0, vdc_entries=0, caller_transfers=0;
            bool advanced=false, next_inline=false, copy_seen=false, address_return=false;
            uint8_t copy_expected[24];
            probe->startup_low_us_resume=true;
            while(((zero?ph->cpu.pc!=0xdac9u:
                       (!advanced || (next_inline ? (!address_return || ph->cpu.pc!=0xa31cu) :
                                      (ph->cpu.pc!=0xa110u && ph->cpu.pc!=0xa291u)))) ||
                    probe->tia.active) && steps++<500000u) {
                if(next_inline && ph->cpu.pc==0xa30au && !probe->tia.active) {
                    for(unsigned j=0;j<sizeof copy_expected;j++)
                        assert(theron_v1_scene_cold_bus_read(&ph->bus,(uint16_t)(0x208eu+j),&copy_expected[j]));
                    copy_seen=true;
                }
                if(next_inline && ph->cpu.pc==0xa294u) {
                    assert(ph->cpu.sp==0xe3u);
                    address_return=true;
                }
                if(next_inline && ph->cpu.pc==0xa291u) {
                    unsigned rejected=0;
                    assert(ph->cpu.sp==0xe3u && collision_glyph_direct_frame(&ph->bus,false,0xe3u));
                    ram[0x1e4]^=1;
                    assert(!theron_v1_collision_glyph_address_step(&ph->bus,&ph->cpu,&rejected,false,0xe3u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xda67u) {
                    assert(ph->cpu.sp==0xdcu && ph->bus.mpr[6]==0x6du);
                    assert(lus_collision_cold_frame(&ph->bus));
                    unsigned rejected=0; ram[0x1e4]^=1;
                    assert(theron_v1_startup_glyph_target_step(&probe->startup_glyph_target_source,
                        &ph->bus,&ph->cpu,&rejected)==THERON_GLYPH_TARGET_INVALID);
                    ram[0x1e4]^=1; assert(!rejected && ph->cpu.sp==0xdcu);
                }
                if(ph->cpu.pc==0x5df0u && !probe->tia.active) {
                    assert(ph->cpu.sp==0xe1u && ph->bus.mpr[6]==0x6au);
                    unsigned rejected=0; ram[0x1e4]^=1;
                    assert(!theron_v1_startup_low_us_collision_resume(&ph->bus,&ph->cpu,&rejected));
                    ram[0x1e4]^=1; assert(!rejected && ph->cpu.sp==0xe1u);
                }
                if(ph->cpu.pc==0x5debu) {
                    assert(ph->cpu.sp==0xe1u && ram[0x1e2]==0x93 && ram[0x1e3]==0xa2);
                    assert(collision_glyph_mapper_frame(&ph->bus,false,0xe3u));
                    unsigned rejected=0;
                    ram[0x1e2]^=1;
                    assert(!theron_v1_collision_glyph_mapper_step(&ph->bus,&ph->cpu,&rejected,false,0xe3u));
                    ram[0x1e2]^=1;
                    assert(rejected==0 && ph->cpu.sp==0xe1u);
                }
                if(ph->cpu.pc==0x5e78u) {
                    unsigned rejected=0;
                    ram[0x1eb]^=1;
                    assert(!theron_v1_startup_low_us_glyph_return_step(&ph->bus,&ph->cpu,&rejected));
                    ram[0x1eb]^=1;
                    assert(ph->cpu.sp==0xe8u && rejected==0);
                }
                if(ph->cpu.pc==0x5e7bu) {
                    /* The next inline descriptor is also valid at the same
                     * wrapper's finish; unrelated pointers are rejected. */
                    uint8_t saved=ram[1];
                    ram[1]=0xbc;
                    assert(lus_render_finish_frame(&ph->bus,&ph->cpu));
                    ram[1]=0xbd;
                    assert(!lus_render_finish_frame(&ph->bus,&ph->cpu));
                    ram[1]=saved;
                    assert(ram[0x1e7]==0x7au && ram[0x1e8]==0x5eu);
                    unsigned rejected=0;
                    ram[0x1ef]^=1;
                    assert(!lus_render_finish_step(&ph->bus,&ph->cpu,&rejected));
                    ram[0x1ef]^=1;
                    assert(ph->cpu.sp==0xe8u && rejected==0);
                }
                if(ph->cpu.pc==0xdabau) {
                    next_inline=true;
                    unsigned rejected=0;
                    ram[0x1ef]^=1;
                    assert(!lus_glyph_inline_step(&ph->bus,&ph->cpu,&rejected,true));
                    ram[0x1ef]^=1;
                    assert(ph->cpu.sp==0xeeu && rejected==0);
                }
                if(ph->cpu.pc==0x59a5u) {
                    unsigned rejected=0;
                    ram[0x1ef]^=1;
                    assert(!lus_post_map_step(&ph->bus,&ph->cpu,&rejected));
                    ram[0x1ef]^=1;
                    assert(ph->cpu.sp==0xec && rejected==0);
                }
                if(ph->cpu.pc==0x5e8bu) {
                    unsigned rejected=0;
                    ram[0x1ef]^=1;
                    assert(!lus_render_finish_step(&ph->bus,&ph->cpu,&rejected));
                    ram[0x1ef]^=1;
                    assert(ph->cpu.sp==0xeau && rejected==0);
                }
                if(ph->cpu.pc==0x5e84u) {
                    assert(ph->cpu.sp==0xeau && ph->cpu.x==5);
                    }
                if(ph->cpu.pc==0xa336u) {
                    advanced=true;
                    unsigned rejected=0;
                    ram[0x1e7]^=1;
                    assert(!gr_us_extra_tail_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e7]^=1;
                    assert(ph->cpu.sp==0xe6u && rejected==0);
                }
                if(ph->cpu.pc==0xa332u) {
                    unsigned rejected=0;
                    ram[0x1e7]^=1;
                    assert(!gr_us_extra_tail_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e7]^=1;
                    assert(ph->cpu.sp==0xe5u && rejected==0);
                }
                if(ph->cpu.pc==0xa1a0u) {
                    unsigned rejected=0;
                    ram[0x1e4]^=1;
                    assert(!gr_us_tile_caller_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xa1bau) {
                    unsigned rejected=0;
                    ram[0x1e2]^=1;
                    assert(!gr_us_tile_adjust_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e2]^=1;
                    assert(ph->cpu.sp==0xe1u && rejected==0);
                }
                if(ph->cpu.pc==0xa283u) {
                    unsigned rejected=0;
                    ram[0x1e2]^=1;
                    assert(!gr_us_tile_caller_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e2]^=1;
                    assert(ph->cpu.sp==0xe1u && rejected==0);
                }
                if(ph->cpu.pc==0xa1b9u) {
                    assert(ram[0x95]==ram[0x93] && ram[0x96]==ram[0x94]);
                }
                if(ph->cpu.pc==0xa1b2u) {
                    ++caller_transfers;
                    unsigned slot=ph->cpu.sp==0xe1u?0x1e2u:0x1e4u;
                    ram[slot]^=1;
                    assert(!gr_us_tile_caller_transfer(&probe->tia,&ph->bus,&ph->cpu,0xe6u,3u));
                    ram[slot]^=1;
                    assert(!probe->tia.active && (ph->cpu.sp==0xe1u || ph->cpu.sp==0xe3u));
                }
                if(ph->cpu.pc==0xa18au) {
                    unsigned rejected=0;
                    ram[0x1e4]^=1;
                    assert(!gr_us_tile_caller_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xa17au) {
                    unsigned rejected=0;
                    ram[0x1e4]^=1;
                    assert(!gr_us_tile_caller_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xa1f7u) {
                    if(!vdc_entries++)
                        for(unsigned k=0;k<2;k++) assert(ram[0xf09+k]==ram[0x8e + k]);
                    unsigned rejected=0;
                    ram[0x1e2]^=1;
                    assert(!gr_us_tile_vdc_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e2]^=1;
                    assert(ph->cpu.sp==0xe1u && rejected==0);
                }
                if(ph->cpu.pc==0xa1d3u) {
                    unsigned rejected=0;
                    ram[0x1e2]^=1;
                    assert(!gr_us_nested_tile_setup_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e2]^=1;
                    assert(ph->cpu.sp==0xe1u && rejected==0);
                }
                if(ph->cpu.pc==0xa132u) {
                    unsigned rejected=0;
                    ram[0x1e4]^=1;
                    assert(!gr_us_nested_glyph_address_step(&ph->bus,&ph->cpu,&rejected,0xe6u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xa110u) {
                    unsigned rejected=0;
                    ram[0x1e4]^=1;
                    assert(!gr_nested_glyph_step(&ph->bus,&ph->cpu,&rejected,false,0xe6u));
                    ram[0x1e4]^=1;
                    assert(ph->cpu.sp==0xe3u && rejected==0);
                }
                if(ph->cpu.pc==0xa319u) {
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdab8,0x80));
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdab9,0x20));
                    ram[0x80]=0x41;
                }
                probe->remaining=0;
                uint16_t before_pc=ph->cpu.pc;
                TheronV1BootBridgeResult result=theron_v1_native_boot_bridge_step(probe,1000);
                if(result!=THERON_BOOT_BRIDGE_STEP && result!=THERON_BOOT_BRIDGE_FRAME)
                    fprintf(stderr,"US glyph bridge stopped at %04x -> %04x SP=%02x result=%d\n",
                        before_pc,ph->cpu.pc,ph->cpu.sp,result);
                assert(result==THERON_BOOT_BRIDGE_STEP || result==THERON_BOOT_BRIDGE_FRAME);
                if(result==THERON_BOOT_BRIDGE_FRAME)
                    assert(theron_v1_native_boot_bridge_next_frame(probe));
            }
            assert(steps<500000u && (probe->startup_low_us_resume==!zero) && !probe->tia.active &&
                   ph->cpu.sp==(zero?0xeeu:0xe6u) && ram[9]==(zero?0x42:0x41));
            if(!zero) {
                uint8_t lo,hi;
                assert(copy_seen);
                for(unsigned j=0;j<sizeof copy_expected;j++) {
                    uint8_t value;
                    assert(theron_v1_scene_cold_bus_read(&ph->bus,(uint16_t)(0x2f09u+j),&value));
                    assert(value==copy_expected[j]);
                }
                assert(ph->bus.mpr[5]==0x71 &&
                    ph->bus.mpr[4]==0x74 &&
                    ram[1]==0xbc && ram[2]==0xda && ram[3]==0x63 && ram[4]==0x5e && ph->cpu.sp==0xe6u);
                assert(vdc_entries>=3 && caller_transfers>=2 &&
                       advanced && probe->startup_low_us_advanced &&
                       next_inline && address_return && !probe->startup_low_us_next_inline && ph->cpu.pc==0xa31cu && ph->bus.mpr[4]==0x74u &&
                       ph->bus.mpr[5]==0x71u);
                assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdab8,0x34));
                assert(theron_v1_scene_cold_bus_write(&ph->bus,0xdab9,0x12));
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdab8,&lo) && lo==0x34);
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdab9,&hi) && hi==0x12);
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdabf,&lo) && lo==0x78);
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0xdac0,&hi) && hi==0x56);
            }
        }
        memcpy(ram,saved_ram,sizeof saved_ram); free(vdc); free(probe);
    }
    ram[0]=0x68;
    if (!jp) {
        /* Compose the real US $C100 sprite frame through the clocked
         * $C39E TAI and the $C200 descriptor. */
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
        assert(probe && vdc);
        TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
        TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
        uint8_t control=0, saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
        theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&probe->startup_far_source));
        assert(theron_v1_native_scene_clip_descriptor_read(raw,(size_t)len,md5,
            &probe->game.scene_clip_descriptor));
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host; *ph=host;
        probe->stage.stage2.host=ph; probe->stage.stage2.audio=&clock;
        probe->phase=BOOT_LOADED; probe->speed=THERON_CPU_CLOCK_HIGH;
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x69; cd[0x36]=0x50;
        const uint8_t outer[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1ea,outer,sizeof outer); ram[0]=0x68;
        ram[0x1e3]=0xe4; ram[0x1e4]=0xc1; ram[0x1e7]=0x70;
        ram[0x1e8]=0x82; ram[0x1e9]=0x4e;
        ram[1]=0x3f; ram[2]=0xc1; ram[3]=0xe2; ram[4]=0xc1;
        ph->cpu=(TheronV1ColdCpu){.pc=0xc39e,.sp=0xe2,.p=0};
        for(unsigned j=0;j<sizeof outer;j++) {
            ram[0x1ea+j]^=1;
            assert(!theron_v1_startup_us_sprite_clip_frame(&ph->bus,&ph->cpu,false));
            ram[0x1ea+j]^=1;
        }
        unsigned steps=0;
        while(ph->cpu.pc!=0xc3a8 && steps++<200u) {
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "US sprite rr=%d pc=%04x sp=%02x mpr3=%02x mpr4=%02x\n",
                rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[3],ph->bus.mpr[4]);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<200 && ph->cpu.sp==0xe2 &&
            line.master.elapsed_master>=(17u+6u*32u)*3u);
        assert(theron_v1_native_scene_clip_bounds_read(raw,(size_t)len,md5,
            &probe->game.scene_clip_bounds));
        steps=0; unsigned flips=0;
        while(ph->cpu.pc!=0xc3f8u && ph->cpu.pc!=0xc1e5u && steps++<200u) {
            assert(theron_v1_startup_us_sprite_bounds_frame(&ph->bus,&ph->cpu));
            for(unsigned j=0;j<sizeof outer;j++) {
                ram[0x1ea+j]^=1;
                assert(!theron_v1_startup_us_sprite_bounds_frame(&ph->bus,&ph->cpu));
                ram[0x1ea+j]^=1;
            }
            if(ph->cpu.pc==0xc2bfu) {
                ++flips; ram[0x1e1]^=1;
                assert(!theron_v1_startup_us_sprite_bounds_frame(&ph->bus,&ph->cpu));
                ram[0x1e1]^=1;
            }
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==
                THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<200 && (ph->cpu.pc==0xc3f8u ? ph->cpu.sp==0xe2u :
            ph->cpu.sp==0xe4u));
        (void)flips;
        assert(theron_v1_native_scene_draw_prefix_read(raw,(size_t)len,md5,
            &probe->game.scene_draw_prefix));
        assert(theron_v1_native_scene_clip_finish_read(raw,(size_t)len,md5,
            &probe->game.scene_clip_finish));
        assert(theron_v1_native_scene_far_call_read(raw,(size_t)len,md5,
            &probe->game.scene_far));
        assert(theron_v1_native_scene_bitmap_setup_read(raw,(size_t)len,md5,
            &probe->game.scene_bitmap_setup));
        assert(theron_v1_native_scene_tile_entry_read(raw,(size_t)len,md5,
            &probe->game.scene_tile_entry));
        assert(theron_v1_native_scene_tile_planes_read(raw,(size_t)len,md5,
            &probe->game.scene_tile_planes));
        assert(theron_v1_native_scene_tile_address_read(raw,(size_t)len,md5,
            &probe->game.scene_tile_address));
        assert(theron_v1_native_scene_vdc_kernel_read(raw,(size_t)len,md5,
            &probe->game.scene_vdc_kernel));
        assert(theron_v1_native_scene_tile_cursor_read(raw,(size_t)len,md5,
            &probe->game.scene_tile_cursor));
        assert(theron_v1_native_scene_row_call_read(raw,(size_t)len,md5,
            &probe->game.scene_row_call));
        assert(theron_v1_native_scene_row_resume_read(raw,(size_t)len,md5,
            &probe->game.scene_row_resume));

        assert(probe->startup_sprite_clip_phase==19u ||
            probe->startup_sprite_clip_phase==21u);
        steps=0; bool branch_checked=false, transfer_checked=false;
        while(probe->startup_sprite_clip_phase>=19u && steps++<2000u) {
            if(ph->cpu.pc==0xc1e5u) {
                /* Exercise both outcomes at the source branch. */
                TheronV1ColdCpu before=ph->cpu;
                uint8_t before_ram[8192],before_mpr[8];
                memcpy(before_ram,ram,sizeof before_ram);
                memcpy(before_mpr,ph->bus.mpr,sizeof before_mpr);
                ph->cpu.p|=2u; probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                    THERON_BOOT_BRIDGE_STEP && ph->cpu.pc==0xc1f7u);
                unsigned z=0;
                while(probe->startup_sprite_clip_phase!=22u && z++<200u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "US sprite return rr=%d pc=%04x sp=%02x phase=%u\n",
                        rr,ph->cpu.pc,ph->cpu.sp,probe->startup_sprite_clip_phase);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(z<200u && ph->cpu.pc==0xc146 && ph->cpu.sp==0xe6);
                ram[0x1e7]^=1; unsigned cycles=0;
                assert(!theron_v1_startup_us_sprite_epilogue_step(&ph->bus,&ph->cpu,&cycles));
                ram[0x1e7]^=1;
                for(unsigned j=0;j<3;j++) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(!probe->startup_sprite_clip_phase && ph->cpu.pc==0x4e83 &&
                    ph->cpu.sp==0xe9 && ph->bus.mpr[5]==0x70);
                for(unsigned j=0;j<3;j++) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(ph->cpu.pc==0x4628 && ph->cpu.sp==0xeb);
                ph->cpu=before; memcpy(ram,before_ram,sizeof before_ram);
                memcpy(ph->bus.mpr,before_mpr,sizeof before_mpr);
                probe->startup_c100_sprite_active=false;
                probe->startup_sprite_clip_phase=21u;
                ph->cpu.p&=(uint8_t)~2u;
                branch_checked=true;
            }
            if(ph->cpu.pc==0xc1e7u) {
                uint8_t source[4]; memcpy(source,ram+0x90,4);
                uint64_t before=line.master.elapsed_master;
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                    THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==0xc1eeu && !probe->tia.active &&
                    !memcmp(source,ram+0x897,4) &&
                    line.master.elapsed_master-before==(17u+6u*4u)*3u);
                transfer_checked=true;
                continue;
            }
            assert(theron_v1_startup_us_sprite_draw_frame(&ph->bus,&ph->cpu,
                probe->startup_sprite_clip_phase!=21u));
            ram[0x1e8]^=1;
            assert(!theron_v1_startup_us_sprite_draw_frame(&ph->bus,&ph->cpu,
                probe->startup_sprite_clip_phase!=21u));
            ram[0x1e8]^=1;
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==
                THERON_BOOT_BRIDGE_STEP);
        }
        assert(branch_checked && transfer_checked && steps<2000 &&
            (probe->startup_sprite_clip_phase==5u ||
             (!probe->startup_sprite_clip_phase && ph->cpu.pc>=0xc140u &&
              ph->cpu.pc<=0xc1ffu)));
        if(probe->startup_sprite_clip_phase==5u) {
            assert(probe->startup_c100_sprite_active && ph->cpu.pc==0xc515u &&
                ph->cpu.sp==0xe1u && theron_v1_startup_c100_sprite_tile_frame(
                &ph->bus,&ph->cpu,false,0x70u));
            ram[0x1e2]^=1;
            assert(!theron_v1_startup_c100_sprite_tile_frame(&ph->bus,&ph->cpu,false,0x70u));
            ram[0x1e2]^=1;
            steps=0;
            unsigned visited=0;
            while(probe->startup_sprite_clip_phase>=5u &&
                  probe->startup_sprite_clip_phase<=10u && steps++<100000u) {
                visited |= 1u << probe->startup_sprite_clip_phase;
                probe->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                    "US tile rr=%d pc=%04x sp=%02x phase=%u mpr5=%02x mpr6=%02x\n",
                    rr,ph->cpu.pc,ph->cpu.sp,probe->startup_sprite_clip_phase,
                    ph->bus.mpr[5],ph->bus.mpr[6]);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<100000u && (visited & (1u<<5)) &&
                (visited & (1u<<6)) && (visited & (1u<<10)) &&
                probe->startup_sprite_clip_phase==11u);
            ram[0xc4]=1; /* Last tile in the row reaches the inline callback. */
            steps=0;
            while(probe->startup_sprite_clip_phase==11u && steps++<50000u) {
                probe->remaining=0;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                    "US row rr=%d pc=%04x sp=%02x mpr6=%02x\n",
                    rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6]);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<50000u && (probe->startup_sprite_clip_phase==6u ||
                probe->startup_sprite_clip_phase==12u ||
                probe->startup_sprite_clip_phase==14u));
            if(probe->startup_sprite_clip_phase==12u) {
                steps=0;
                while(probe->startup_sprite_clip_phase==12u && steps++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(steps<100u && probe->startup_sprite_clip_phase==13u);
                steps=0;
                while(probe->startup_sprite_clip_phase==13u && steps++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(steps<100u && probe->startup_sprite_clip_phase==12u &&
                    ph->cpu.pc==0xc540u);
            }
        }

        memcpy(ram,saved_ram,sizeof saved_ram); cd[0x36]=0x50;
        free(vdc); free(probe);
    }
    if (!jp) {
        /* $BA88 is a CPU helper, including $BAB5 BBR2. The
         * $B962 surface routine owns the unrelated TII instructions. */
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe);
        assert(probe);
        TheronV1HostLineClock line={0};
        TheronV1HostAudioClockBridge audio_clock={.line=&line};
        uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
        *ph=host; probe->stage.stage2.host=ph; probe->stage.stage2.audio=&audio_clock;
        probe->phase=BOOT_LOADED; probe->speed=THERON_CPU_CLOCK_HIGH;
        assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
            &probe->game.scene_main_source));
        ph->bus.mpr[2]=0x68; ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x69;
        const uint8_t selected[]={0x27,0x46,0x6a,0x39,0xda,0x7d,0x45,0x6f,0xce,
            0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1ea,selected,sizeof selected);
        ram[1]=0x72; ram[2]=0x4e; ram[3]=0xd9; ram[4]=0xba;
        ram[0x1e1]=0x2a; ram[0x1e2]=0xbc;
        ram[0x1e3]=0xea; ram[0x1e4]=0xbb;
        ram[0x1e5]=0x24; ram[0x1e6]=0xbb;
        for(unsigned bit=0;bit<2;bit++) {
            ph->cpu=(TheronV1ColdCpu){.pc=0xbab5,.sp=0xe0};
            ram[0xb7]=bit?4:0; probe->remaining=0;
            assert(theron_v1_startup_bc09_owns(&ph->bus,&ph->cpu));
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==(bit?0xbab8:0xbaba) &&
                probe->remaining==(bit?18u:24u) && !probe->tia.active);
        }
        memcpy(ram,saved_ram,sizeof saved_ram); free(probe);
    }
    host.cpu=(TheronV1ColdCpu){.pc=jp?0xce07:0xce1a,.a=1,.x=0,.y=2,.p=1,.sp=0xf2};
    b.stage.stage2.host=&host; b.startup_ready=true; b.startup_play_far=true;
    b.startup_reference_far=false; b.startup_phase=START_IDLE;
    b.speed=THERON_CPU_CLOCK_HIGH;
    TheronV1BootBridgeResult result=THERON_BOOT_BRIDGE_ERROR;
    assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
    assert(b.startup_nested_far && !b.startup_reference_far &&
        b.startup_phase==START_FAR && host.cpu.pc==(jp?0x45dd:0x45e3) &&
        host.cpu.sp==0xf0 && b.remaining==21u);
    assert(ram[0x1f1]==(jp?0x09:0x1c) && ram[0x1f2]==0xce);
    /* The selected C7 body makes a second, nonzero far call from $68.
     * Exercise bridge ownership through the nested mapper and bitmap JSR. */
    memset(&b,0,sizeof b); memset(ram,0,8192);
    assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
    assert(theron_v1_startup_c7_prefix_read(raw,(size_t)len,md5,&b.startup_c7_source));
    const uint8_t nested[]={jp?0x21:0x27,0x46,0x6b,jp?0xe9:0xf7,0xc7,
        jp?0x77:0x7d,0x45,jp?0x21:0x27,0x46,0x6a,jp?0x0b:0x1e,0xce,
        jp?0x77:0x7d,0x45,jp?0xa9:0xbc,0xcc,jp?0x77:0x7d,0x45,
        jp?0x21:0x27,0x46,0x69,jp?0x04:0x07,0x42,0x3f,0x40};
    memcpy(ram+0x1e7,nested,sizeof nested); ram[0]=0x68;
    host.bus.mpr[2]=0x68; host.bus.mpr[3]=0x74; host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x6b;
    host.cpu=(TheronV1ColdCpu){.pc=jp?0x4927:0x492d,.sp=0xe6,.p=3,.a=1,.x=0,.y=2};
    b.stage.stage2.host=&host; b.startup_ready=true; b.startup_play_far=true;
    b.startup_nested_far=true; b.startup_c7_far=true; b.speed=THERON_CPU_CLOCK_HIGH;
    unsigned steps=0;
    do {
        b.remaining=0;
        assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
        assert(++steps<100);
    } while(host.cpu.pc!=(jp?0xb920:0xb9a3));
    assert(b.startup_c7_child_far && !b.startup_c7_prefix_active &&
        host.cpu.sp==0xdf && host.cpu.a==8 && host.cpu.y==8 && host.bus.mpr[5]==0x70);
    assert(ram[0x1e0]==(jp?0x00:0x0e) && ram[0x1e1]==0xc8);
    /* Direct selected empty-slot JSR into the bit setter. The caller
     * retains its selected far frame after the setter's RTS. */
    memset(&b,0,sizeof b); memset(ram,0,8192);
    assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,&b.startup_far_source));
    memcpy(ram+0x1f3,frame,sizeof frame);
    ram[0]=0x68;
    ram[0x1f1]=jp?0x59:0x6c; ram[0x1f2]=0xce;
    host.bus.mpr[2]=0x68; host.bus.mpr[3]=0x6b;
    host.bus.mpr[5]=0x70; host.bus.mpr[6]=0x6a;
    host.cpu=(TheronV1ColdCpu){.pc=jp?0x5ba3:0x5ba5,.sp=0xf0,
                             .a=0x5b,.x=0,.y=8,.p=0};
    b.stage.stage2.host=&host; b.startup_ready=true;
    b.startup_ground_selected_glyph_far=true;
    b.startup_phase=START_RESTORE; b.speed=THERON_CPU_CLOCK_HIGH;
    unsigned bit=(jp?0x296fu:0x2970u)&8191u;
    ram[bit]=0x04;
    for(unsigned i=0;i<3;i++) {
      b.remaining=0;
      assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
      assert(b.remaining==(i==2?21u:15u));
    }
    assert(host.cpu.pc==(jp?0xce5a:0xce6d) && host.cpu.sp==0xf2 && ram[bit]==0x5f);
    b.remaining=0;
    assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
    assert(host.cpu.pc==(jp?0xd9fb:0xda0e) && host.cpu.sp==0xf0);
    /* The inline helper leaves its fixed return above the selected
     * caller. Exercise the direction child and the caller through its
     * next far JSR, with a nonempty direction mask. */
    ram[(jp?0x2977u:0x2978u)&8191u]=1;
    unsigned count=0;
    while(host.cpu.pc!=(jp?0xda22u:0xda35u) && count++<100u) {
      b.remaining=0;
      bool ok=step_startup_scene(&b,&result);
      if(!ok || result!=THERON_BOOT_BRIDGE_STEP)
        fprintf(stderr,"empty failed jp=%d pc=%04x sp=%02x result=%u count=%u\n",
          jp,host.cpu.pc,host.cpu.sp,result,count);
      assert(ok && result==THERON_BOOT_BRIDGE_STEP);
    }
    assert(count<100u && host.cpu.sp==0xeeu);
    if (jp) {
        /* $DA22 is a low-bank descriptor, not a $6D glyph target. */
        assert(startup_jp_direct_frame(&host.bus,host.cpu.sp));
        ram[0x1ef]^=1;
        assert(!startup_jp_direct_frame(&host.bus,host.cpu.sp));
        ram[0x1ef]^=1;
        b.startup_phase=START_FAR;
        count=0;
        while(b.startup_phase!=START_IDLE && count++<50u) {
            b.remaining=0;
            assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(count<50 && host.cpu.pc==0x4e2c && host.cpu.sp==0xe9 &&
            host.bus.mpr[6]==0x6a && ram[0x1ea]==0x21 && ram[0x1eb]==0x46 &&
            ram[0x1ec]==0x6a && ram[0x1ed]==0x26 && ram[0x1ee]==0xda);
        unsigned cycles=0;
        ram[0x1ea]^=1;
        assert(!theron_v1_startup_4e2c_step(&host.bus,&host.cpu,&cycles));
        ram[0x1ea]^=1;
        count=0;
        while(host.cpu.pc!=0x4e3b && count++<30u) {
            assert(theron_v1_startup_4e2c_step(&host.bus,&host.cpu,&cycles) && cycles);
        }
        assert(count<30 && host.cpu.sp==0xe9 && host.bus.mpr[6]==0x69 &&
            host.cpu.a==1 && ram[0x18a]==0 && ram[0x18b]==0 &&
            ram[7]==3);
        /* Both descriptor branches execute under the same far frame. */
        TheronV1ColdCpu saved=host.cpu;
        uint8_t saved_mpr[8],saved_ram[8192];
        memcpy(saved_mpr,host.bus.mpr,8); memcpy(saved_ram,ram,8192);
        if(jp) for(unsigned y=2;y<=4;y++) {
            TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe);
            assert(probe);
            TheronV1HostLineClock line={0};
            TheronV1HostAudioClockBridge audio_clock={.line=&line};
            memcpy(ram,saved_ram,8192);
            probe->stage.runtime.host=host;
            TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
            memcpy(ph->bus.mpr,saved_mpr,8);
            probe->stage.stage2.host=ph; probe->stage.stage2.audio=&audio_clock;
            probe->phase=BOOT_LOADED; probe->startup_ready=true;
            probe->startup_far_source.jp=true; probe->speed=THERON_CPU_CLOCK_HIGH;
            assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,
                &probe->startup_far_source));
            ph->cpu=(TheronV1ColdCpu){.pc=0x4e75,.sp=0xe9,.y=y};
            assert(theron_v1_startup_jp_post_outline_step(&ph->bus,&ph->cpu,&cycles));
            assert(ph->cpu.pc==0x4e77 && cycles==2);
            unsigned n=0;
            uint16_t end=y==2?0xc100u:y==3?0x48a8u:0x4e9eu;
            while(ph->cpu.pc!=end && n++<10u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                    THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<10 && ph->cpu.pc==end);
            if(y==2) {
                assert(ph->cpu.sp==0xe7 && ram[0x1e8]==0x7d && ram[0x1e9]==0x4e);
                n=0;
                while(ph->cpu.pc!=0xc12du && n++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100 && ph->cpu.sp==0xe6 && ph->bus.mpr[5]==0x70 &&
                    ph->bus.mpr[3]==0x75 && ram[0x1e7]==0x70);
                {
                    /* The first descriptor has nonzero width and height.
                     * Run the actual bitmap gateway and rectangle return. */
                    TheronV1ColdCpu before=ph->cpu;
                    uint8_t before_ram[8192], before_mpr[8];
                    memcpy(before_ram,ram,sizeof before_ram);
                    memcpy(before_mpr,ph->bus.mpr,8);
                    Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
                    TheronV1HostLineClock lc={0};
                    TheronV1HostAudioClockBridge ac={0};
                    TheronV1AdpcmSchedule au={0};
                    TheronV1VdcDisplayClock dc={0}; uint8_t control=0;
                    theron_v1_vdc_device_init(vdc);
                    assert(theron_v1_vdc_display_frame_begin(&dc,vdc));
                    assert(theron_v1_adpcm_schedule_init(&au,44100));
                    assert(theron_v1_host_line_clock_bind(&lc,&dc,&control,0,0,scan,NULL));
                    assert(theron_v1_host_audio_clock_bind(&ac,&lc,&au));
                    probe->stage.stage2.audio=&ac;
                    unsigned k=0;
                    while(ph->cpu.pc!=0xb92a && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100 && ph->cpu.sp==0xe4 && ram[1]==0x2f &&
                        ram[2]==0xc1 && ram[3]==0x2a && ram[4]==0xb9);
                    assert(theron_v1_startup_b92a_owns(&ph->bus,&ph->cpu));
                    ram[0x1e7]^=1;
                    assert(!theron_v1_startup_b92a_owns(&ph->bus,&ph->cpu));
                    ram[0x1e7]^=1;
                    k=0;
                    while(ph->cpu.pc!=0xb8c3 && k++<30u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<30 && ph->cpu.sp==0xe2 && ram[0x1e3]==0x45 &&
                        ram[0x1e4]==0xb9);
                    assert(theron_v1_startup_b8c3_rect_owns(&ph->bus,&ph->cpu));
                    ram[0x1e3]^=1;
                    assert(!theron_v1_startup_b8c3_rect_owns(&ph->bus,&ph->cpu));
                    ram[0x1e3]^=1;
                    k=0;
                    while(ph->cpu.pc!=0xb946 && k++<40u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<40 && ph->cpu.sp==0xe4);
                    k=0;
                    while(ph->cpu.pc!=0xb959 && k++<10000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<10000 && ph->cpu.sp==0xe4);
                    ram[0x1e7]^=1;
                    unsigned b959cycles=0;
                    assert(!theron_v1_startup_b959_call(&ph->bus,&ph->cpu,&b959cycles));
                    ram[0x1e7]^=1;
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                    assert(ph->cpu.pc==0xb9a1 && ph->cpu.sp==0xe2 &&
                        ram[0x1e3]==0x5a && ram[0x1e4]==0xb9 &&
                        ram[1]==0x2f && ram[2]==0xc1);
                    assert(theron_v1_selected_pixel_read(raw,(size_t)len,md5,
                        &probe->startup_pixel_source));
                    k=0;
                    while(ph->cpu.pc!=0xb9cd && k++<1000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<1000 && ph->cpu.sp==0xe2);
                    assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,
                        &probe->startup_bitmap_source));
                    k=0;
                    while(ph->cpu.pc!=0xba04 && k++<1000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<1000 && ph->cpu.sp==0xe2);
                    assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,
                        &probe->startup_rect_source));
                    k=0;
                    while(ph->cpu.pc!=0x59a3 && k++<10000u) {
                        probe->remaining=0;
                        do { int rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"tail fail pc=%04x sp=%02x p=%02x ptr=%02x%02x dst=%02x%02x rr=%d\n",ph->cpu.pc,ph->cpu.sp,ph->cpu.p,ram[2],ram[1],ram[4],ram[3],rr);
 assert(rr==THERON_BOOT_BRIDGE_STEP); } while(0);
                    }
                    assert(k<10000 && ph->cpu.sp==0xe4 &&
                        probe->tia.active==false && ph->bus.mpr[5]==0x70);




                    assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
                        &probe->game.scene_main_source));
                    k=0;
                    while(ph->cpu.pc!=0xc135 && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100 && ph->cpu.sp==0xe6 && !probe->startup_ba_dispatch);
                    k=0;
                    while(ph->cpu.pc!=0xb92a && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100 && ph->cpu.sp==0xe4 && ram[1]==0x37 && ram[2]==0xc1);
                    k=0;
                    while(ph->cpu.pc!=0xb8c3 && k++<30u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<30 && ph->cpu.sp==0xe2);
                    k=0;
                    while(ph->cpu.pc!=0xc13d && k++<10000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<10000 && ph->cpu.sp==0xe6 && !probe->startup_ba_dispatch);
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                    assert(ph->cpu.pc==0xc1df && ph->cpu.sp==0xe4 &&
                        ram[0x1e5]==0x3f && ram[0x1e6]==0xc1);
                    assert(theron_v1_native_scene_clip_descriptor_read(raw,(size_t)len,md5,
                        &probe->game.scene_clip_descriptor));
                    k=0;
                    while(ph->cpu.pc!=0xc247u && k++<1000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<1000 && ph->cpu.sp==0xe0 &&
                        theron_v1_startup_jp_sprite_clip_frame(&ph->bus,&ph->cpu,true));
                    ram[0x1e7]^=1;
                    assert(!theron_v1_startup_jp_sprite_clip_frame(&ph->bus,&ph->cpu,true));
                    ram[0x1e7]^=1;
                    assert(theron_v1_native_scene_clip_bounds_read(raw,(size_t)len,md5,
                        &probe->game.scene_clip_bounds));
                    k=0;
                    while(ph->cpu.pc!=0xc3f8u && ph->cpu.pc!=0xc1e5u &&
                          k++<1000u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<1000);
                    if(ph->cpu.pc==0xc3f8u) {
                        assert(ph->cpu.sp==0xe2 &&
                            theron_v1_startup_jp_sprite_bounds_frame(&ph->bus,&ph->cpu));
                        ram[0x1e7]^=1;
                        assert(!theron_v1_startup_jp_sprite_bounds_frame(&ph->bus,&ph->cpu));
                        ram[0x1e7]^=1;
                    } else assert(ph->cpu.sp==0xe4);
                    assert(theron_v1_native_scene_draw_prefix_read(raw,(size_t)len,md5,
                        &probe->game.scene_draw_prefix));
                    assert(theron_v1_native_scene_clip_finish_read(raw,(size_t)len,md5,
                        &probe->game.scene_clip_finish));
                    assert(theron_v1_native_scene_far_call_read(raw,(size_t)len,md5,
                        &probe->game.scene_far));
                    k=0;
                    while(probe->startup_sprite_clip_phase && k++<1000u) {
                        if (ph->cpu.pc==0xc1e5u) {
                            /* Exercise the alternate draw branch with the
                             * genuine JP caller and mapped source. Restore
                             * the fixture afterwards for the natural branch. */
                            TheronV1NativeBootBridge *saved=malloc(sizeof *saved);
                            Theron_V1_VdcDevice *sv=malloc(sizeof *sv);
                            assert(saved && sv);
                            /* Replay the observed post-draw inline return.
                             * The low-bank pixel frame also matches this
                             * stack, but the live C100 owner must retain it. */
                            assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,
                                &probe->startup_bitmap_source));
                            assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,
                                &probe->startup_rect_source));
                            *saved=*probe; *sv=*vdc;
                            TheronV1HostLineClock sl=lc;
                            TheronV1HostAudioClockBridge sa=ac;
                            TheronV1AdpcmSchedule su=au;
                            TheronV1VdcDisplayClock sd=dc;
                            uint8_t sr[8192],sm[8];
                            memcpy(sr,ram,sizeof sr); memcpy(sm,ph->bus.mpr,8);
                            TheronV1ColdCpu saved_cpu=ph->cpu;
                            probe->startup_c100_sprite_active=true;
                            probe->startup_sprite_clip_phase=4u;
                            probe->startup_sprite_saved_mpr5=0x70;
                            probe->startup_sprite_resume_target=0xc146;
                            ph->cpu.pc=0x59a3; ph->cpu.sp=0xe4; ph->cpu.p=0;
                            ph->cpu.a=7;
                            ram[1]=0x3f; ram[2]=0xc1; ram[3]=0xe2; ram[4]=0xc1;
                            probe->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                THERON_BOOT_BRIDGE_STEP && ph->cpu.pc==0x59a4);
                            ph->cpu=saved_cpu;
                            *probe=*saved; memcpy(ram,sr,sizeof sr); memcpy(ph->bus.mpr,sm,8);
                            ph->cpu.p&=(uint8_t)~2u;
                            unsigned z=0;
                            while(probe->startup_sprite_clip_phase!=5u && z++<100u) {
                                probe->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                    THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(z<100u && probe->startup_c100_sprite_active &&
                                ph->cpu.pc==0xc515u && ph->cpu.sp==0xe1u &&
                                theron_v1_startup_c100_sprite_tile_frame(
                                    &ph->bus,&ph->cpu,true,0x70u) &&
                                !theron_v1_startup_c100_sprite_tile_frame(
                                    &ph->bus,&ph->cpu,false,0x70u));
                            ram[0x1e8]^=1;
                            assert(!theron_v1_startup_c100_sprite_tile_frame(
                                &ph->bus,&ph->cpu,true,0x70u));
                            ram[0x1e8]^=1;
                            assert(theron_v1_native_scene_bitmap_setup_read(raw,(size_t)len,md5,
                                &probe->game.scene_bitmap_setup));
                            assert(theron_v1_native_scene_tile_entry_read(raw,(size_t)len,md5,
                                &probe->game.scene_tile_entry));
                            assert(theron_v1_native_scene_tile_planes_read(raw,(size_t)len,md5,
                                &probe->game.scene_tile_planes));
                            assert(theron_v1_native_scene_tile_address_read(raw,(size_t)len,md5,
                                &probe->game.scene_tile_address));
                            assert(theron_v1_native_scene_vdc_kernel_read(raw,(size_t)len,md5,
                                &probe->game.scene_vdc_kernel));
                            assert(theron_v1_native_scene_tile_cursor_read(raw,(size_t)len,md5,
                                &probe->game.scene_tile_cursor));
                            assert(theron_v1_native_scene_row_call_read(raw,(size_t)len,md5,
                                &probe->game.scene_row_call));
                            assert(theron_v1_native_scene_row_resume_read(raw,(size_t)len,md5,
                                &probe->game.scene_row_resume));
                            z=0;
                            while(probe->startup_sprite_clip_phase==5u && z++<100u) {
                                probe->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                    THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(z<100u && probe->startup_sprite_clip_phase==6u);
                            z=0;
                            while(probe->startup_sprite_clip_phase==6u && z++<100u) {
                                probe->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                    THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(z<100u && probe->startup_sprite_clip_phase==7u);
                            z=0;
                            while(probe->startup_sprite_clip_phase>=7u &&
                                  probe->startup_sprite_clip_phase<=10u && z++<1000u) {
                                probe->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                    THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(z<1000u && probe->startup_sprite_clip_phase==11u);
                            ram[0xc4]=1;
                            z=0;
                            while(probe->startup_sprite_clip_phase==11u && z++<50000u) {
                                probe->remaining=0;
                                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                                    THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(z<50000u && (probe->startup_sprite_clip_phase==6u ||
                                probe->startup_sprite_clip_phase==12u ||
                                probe->startup_sprite_clip_phase==14u));
                            *probe=*saved; *vdc=*sv; lc=sl; ac=sa; au=su; dc=sd;
                            memcpy(ram,sr,sizeof sr); memcpy(ph->bus.mpr,sm,8);
                            free(sv); free(saved);
                        }
                        if (ph->cpu.pc==0xc146u) {
                            unsigned cycles=0;
                            ram[0x1e7]^=1;
                            assert(!theron_v1_startup_jp_c100_return_step(
                                &ph->bus,&ph->cpu,&cycles));
                            ram[0x1e7]^=1;
                        }
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<1000 && ph->cpu.pc==0x4f0eu && ph->cpu.sp==0xe9u &&
                        ph->bus.mpr[5]==0x70u);
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                    assert(ph->cpu.pc==0x4f10u && ph->cpu.sp==0xe9u);
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                    assert(ph->cpu.pc==0x4622u && ph->cpu.sp==0xebu);
                    /* Resume the actual reverse mapper and the caller that
                     * selected this bitmap. The restored bank is $6A. */
                    assert(ram[0x1ec]==0x6a && ram[0x1ed]==0x26 &&
                        ram[0x1ee]==0xda);
                    probe->startup_low_jp_restore=true;
                    probe->startup_phase=START_RESTORE;
                    k=0;
                    while(probe->startup_phase==START_RESTORE && k++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP restore rr=%d pc=%04x sp=%02x mpr6=%02x phase=%u\n",
                            rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6],probe->startup_phase);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u && ph->cpu.pc==0xda27u && ph->cpu.sp==0xeeu &&
                        ph->bus.mpr[6]==0x6a && probe->startup_low_jp_resume);
                    k=0;
                    while(probe->startup_low_jp_resume && k++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP resume rr=%d pc=%04x sp=%02x mpr6=%02x\n",
                            rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6]);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u);
                    assert(ph->cpu.pc==0xda2fu && ph->cpu.sp==0xeeu);
                    k=0;
                    while(ph->cpu.pc!=0x4e2cu && k++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP reentry rr=%d pc=%04x sp=%02x mpr6=%02x phase=%u\n",
                            rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6],probe->startup_phase);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u && ph->cpu.sp==0xe9u && ph->bus.mpr[6]==0x6au &&
                        ram[0x1ed]==0x33 && ram[0x1ee]==0xda);
                    k=0;
                    while(ph->cpu.pc!=0xb920u && ph->cpu.pc!=0x4e75u && k++<50u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP outline rr=%d pc=%04x sp=%02x mpr6=%02x phase=%u\n",
                            rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6],probe->startup_phase);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<50u && ph->bus.mpr[6]==0x69u);
                    assert(ph->cpu.pc==0x4e75u && ph->cpu.sp==0xe9u);
                    k=0;
                    while(ph->cpu.pc!=0xc100u && k++<20u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<20u && ph->cpu.sp==0xe7u &&
                        ram[0x1e8]==0x7d && ram[0x1e9]==0x4e);
                    k=0;
                    while(ph->cpu.pc!=0xc12du && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u && ph->cpu.sp==0xe6u &&
                        theron_v1_startup_jp_c100_bitmap_frame(&ph->bus));
                    /* The next outline's first bitmap is a fresh JSR
                     * with the same $4E7D caller. Keep the live mapper
                     * and inline-helper frames through the handoff. */
                    k=0;
                    while(ph->cpu.pc!=0xb92au && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u && ph->cpu.sp==0xe4u && ram[1]==0x2f &&
                        ram[2]==0xc1 && ram[3]==0x2a && ram[4]==0xb9 &&
                        theron_v1_startup_b92a_owns(&ph->bus,&ph->cpu));
                    k=0;
                    while(ph->cpu.pc!=0xb8c3u && k++<30u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<30u && ph->cpu.sp==0xe2u &&
                        theron_v1_startup_b8c3_rect_owns(&ph->bus,&ph->cpu));
                    k=0;
                    while(ph->cpu.pc!=0x4622u && k++<200000u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP second draw rr=%d pc=%04x sp=%02x mpr6=%02x phase=%u clip=%u\n",
                            rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6],probe->startup_phase,
                            probe->startup_sprite_clip_phase);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<200000u && ph->cpu.sp==0xebu &&
                        ph->bus.mpr[6]==0x69u && ram[0x1ec]==0x6a &&
                        ram[0x1ed]==0x33 && ram[0x1ee]==0xda);
                    probe->startup_low_jp_restore=true;
                    probe->startup_phase=START_RESTORE;
                    k=0;
                    while(probe->startup_phase==START_RESTORE && k++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==
                            THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u && ph->cpu.pc==0xda34u &&
                        ph->bus.mpr[6]==0x6au && probe->startup_low_jp_resume);
                    k=0;
                    while(probe->startup_low_jp_resume && k++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP second resume rr=%d pc=%04x sp=%02x phase=%u\n",
                            rr,ph->cpu.pc,ph->cpu.sp,probe->startup_phase);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(k<100u);


                    probe->stage.stage2.audio=&audio_clock;
                    free(vdc);
                    ph->cpu=before; memcpy(ram,before_ram,sizeof before_ram);
                    memcpy(ph->bus.mpr,before_mpr,8);
                    memset(&probe->tia,0,sizeof probe->tia);
                }
                const uint16_t src[]={0x76f7,0x76ff,0x7707};
                for(unsigned j=0;j<3;j++) {
                    uint8_t expected,actual;
                    assert(theron_v1_scene_cold_bus_read(&ph->bus,
                        (uint16_t)(src[j]+ph->cpu.x),&expected));
                    assert(theron_v1_scene_cold_bus_read(&ph->bus,
                        (uint16_t)(0xc140u+j),&actual) && actual==expected);
                }
                /* The first inline bitmap uses the $C12F descriptor,
                 * with saved MPR5 and $4E7D below the JSR frame. */
                Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc);
                TheronV1VdcDisplayClock display={0};
                TheronV1AdpcmSchedule schedule={0};
                uint8_t control=0;
                assert(vdc);
                theron_v1_vdc_device_init(vdc);
                assert(theron_v1_vdc_display_frame_begin(&display,vdc));
                assert(theron_v1_adpcm_schedule_init(&schedule,44100));
                assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
                assert(theron_v1_host_audio_clock_bind(&audio_clock,&line,&schedule));
                uint8_t srcbuf[21]; memcpy(srcbuf,ram+0xa7,21);
                n=0;
                while(ph->cpu.pc!=0xb92au && n++<60u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<60 && ph->cpu.sp==0xe4 &&
                    ram[1]==0x2f && ram[2]==0xc1 && ram[3]==0x2a && ram[4]==0xb9 &&
                    !memcmp(srcbuf,ram+0xf2c,21) && ram[0x1e7]==0x70);
                free(vdc);
                memcpy(ram,saved_ram,8192);
                ph->cpu=(TheronV1ColdCpu){.pc=0x4e75,.sp=0xe9,.y=2};
                cd[0xe75]^=1;
                assert(!theron_v1_startup_jp_post_outline_step(&ph->bus,&ph->cpu,&cycles));
                cd[0xe75]^=1;
            } else if(y==3)
                assert(ph->cpu.sp==0xe7 && ram[0x1e8]==0x87 && ram[0x1e9]==0x4e);
            else assert(ph->cpu.sp==0xe9);
            free(probe);
        }
        /* Test the authentic descriptor bases through the public bridge. */
        if(jp) for(unsigned second=0;second<3;second++) {
            TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe);
            assert(probe);
            TheronV1HostLineClock line={0};
            TheronV1HostAudioClockBridge audio_clock={.line=&line};
            memcpy(ram,saved_ram,8192);
            probe->stage.runtime.host=host;
            TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
            memcpy(ph->bus.mpr,saved_mpr,8);
            probe->stage.stage2.host=ph;
            probe->stage.stage2.audio=&audio_clock;
            probe->phase=BOOT_LOADED; probe->startup_ready=true; probe->startup_far_source.jp=true;
            probe->speed=THERON_CPU_CLOCK_HIGH;
            assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
                &probe->game.scene_main_source));
            uint16_t base=second==2?0x4ea6:second?0x4e6d:0x4e59;
            if(second==2) {
                /* Live $C100 outline retains the prior far gateway. */
                const uint8_t frame[]={0x21,0x46,0x6a,0xc0,0xd9,0x77,0x45,
                    0xe8,0xda,0x77,0x45,0x5c,0xce,0x77,0x45,0xa9,0xcc,
                    0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
                memcpy(ram+0x1e6,frame,sizeof frame);
            }
            ram[1]=(uint8_t)base; ram[2]=(uint8_t)(base>>8);
            ram[3]=0x56; ram[4]=0xba;
            assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,
                &probe->startup_far_source));
            ph->cpu=(TheronV1ColdCpu){.pc=0xbabc,.sp=second==2?0xe3:0xe7,
                .a=second==2?0x0e:6,.y=second==2?0x0e:0};
            unsigned n=0;
            do {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==
                    THERON_BOOT_BRIDGE_STEP);
                if(n==0) assert(probe->startup_ba_dispatch &&
                    probe->startup_ba_dispatch_target==base+ph->cpu.a);
                assert(++n<20);
            } while(probe->startup_ba_dispatch);
            assert(ph->cpu.pc==base+(second==2?0x0eu:6u) &&
                ph->cpu.sp==(second==2?0xe5:0xe9));
            if(second==2) {
                assert(ph->cpu.pc==0x4eb4);
                /* Execute the live selected prefix through the first BSR. */
                ram[0x8b]=3;
                uint8_t expected=0,actual=0,prior=0;
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f3f,&expected));
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f36,&prior));
                ram[0x1e6]^=1;
                TheronV1ColdCpu invalid=ph->cpu;
                unsigned cycles=0;
                assert(!theron_v1_startup_jp_post_outline_step(&ph->bus,&invalid,&cycles));
                ram[0x1e6]^=1;
                n=0;
                while(ph->cpu.pc!=0x4f11 && n++<10u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n==6 && ph->cpu.sp==0xe3 && ph->cpu.x==0x34 &&
                    ram[0x1e4]==0xc2 && ram[0x1e5]==0x4e);
                assert(theron_v1_scene_cold_bus_read(&ph->bus,0x4f36,&actual) && actual==expected);
                assert(theron_v1_scene_cold_bus_write(&ph->bus,0x4f36,prior));
                /* The first BSR enters a self-modifying helper. Its
                 * operands are data for the subsequent two bitmap calls. */
                const uint16_t modified[]={0x4f37,0x4f2f,0x4f3a,0x4f38,0x4f32};
                uint8_t saved_code[5],a=ph->cpu.a;
                for(unsigned j=0;j<5;j++)
                    assert(theron_v1_scene_cold_bus_read(&ph->bus,modified[j],&saved_code[j]));
                ram[0]=0x68; n=0;
                while(ph->cpu.pc!=0xb920u && n++<40u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                    assert(probe->remaining);
                }
                assert(n<40 && ph->cpu.sp==0xe1 && ph->bus.mpr[5]==0x70 &&
                    ram[0x1e2]==0x2d && ram[0x1e3]==0x4f &&
                    ram[0x1e4]==0xc2 && ram[0x1e5]==0x4e);
                const uint8_t values[]={0x34,0x34,a,(uint8_t)((a^0xffu)+0x1cu),
                    (uint8_t)(0x19u-a)};
                for(unsigned j=0;j<5;j++) {
                    assert(theron_v1_scene_cold_bus_read(&ph->bus,modified[j],&actual) &&
                        actual==values[j]);
                }
                /* Follow both real inline descriptors through the bitmap,
                 * restoring the saved pointer before the second JSR and RTS. */
                Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
                TheronV1VdcDisplayClock display={0};
                TheronV1AdpcmSchedule schedule={0};
                uint8_t control=0;
                theron_v1_vdc_device_init(vdc);
                assert(theron_v1_vdc_display_frame_begin(&display,vdc));
                assert(theron_v1_adpcm_schedule_init(&schedule,44100));
                assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
                assert(theron_v1_host_audio_clock_bind(&audio_clock,&line,&schedule));
                assert(theron_v1_selected_pixel_read(raw,(size_t)len,md5,
                    &probe->startup_pixel_source));
                assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,
                    &probe->startup_bitmap_source));
                assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,
                    &probe->startup_rect_source));
                unsigned bitmaps=0,second_calls=0,jumps=0;
                n=0;
                while(ph->cpu.pc!=0x4eddu && n++<4000000u) {
                    if(ph->cpu.pc==0xb920u) ++bitmaps;
                    if(ph->cpu.pc==0x4f33u) ++second_calls;
                    if(ph->cpu.pc==0x59b6u) ++jumps;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "shape bitmap stop pc=%04x sp=%02x rr=%d n=%u b=%u j=%u ptr=%02x%02x dst=%02x%02x\n",
                        ph->cpu.pc,ph->cpu.sp,rr,n,bitmaps,jumps,ram[2],ram[1],ram[4],ram[3]);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && bitmaps==7 && second_calls==3 && jumps==7 &&
                    ph->cpu.sp==0xe5);
                assert(ph->cpu.x==3 && ph->cpu.sp==0xe5);
                /* The final outline invokes $4EFA once by BSR and
                 * falls through it once before returning to the gateway. */
                unsigned final_bsr=0,final_fall=0;
                n=0;
                while(!(ph->cpu.pc==0x4efau && ph->cpu.sp==0xe5u) && n++<4000000u) {
                    if(ph->cpu.pc==0x4ee7u) ++final_bsr;
                    if(ph->cpu.pc==0x4ee9u) ++final_fall;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "final outline stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && final_bsr==1 && final_fall==1 &&
                    ph->cpu.sp==0xe5u && ph->bus.mpr[6]==0x69u);
                /* The fallthrough outline enters the bitmap without a
                 * preceding BSR. Follow its distinct stack to the gateway. */
                unsigned direct=0,returns=0;
                n=0;
                while(ph->cpu.pc!=0x4622u && n++<4000000u) {
                    if(ph->cpu.pc==0xb920u) ++direct;
                    if(ph->cpu.pc==0x4f10u) ++returns;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "direct outline stop pc=%04x sp=%02x n=%u rr=%d ptr=%02x%02x dst=%02x%02x direct=%d shape=%d stack=%02x %02x %02x %02x %02x %02x\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr,ram[2],ram[1],ram[4],ram[3],
                        theron_v1_startup_jp_shape_direct_frame(&ph->bus),
                        theron_v1_startup_jp_shape_frame(&ph->bus),
                        ram[0x1e1],ram[0x1e2],ram[0x1e3],ram[0x1e4],ram[0x1e5],ram[0x1e6]);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && direct==1 && returns==1 &&
                    ph->cpu.sp==0xe7u && ph->bus.mpr[6]==0x69u);
                /* Return through $D9C1 and the enclosing trampoline. Select
                 * the nonempty branch using live RAM inputs, then execute
                 * the $DB02 far call and its distinct $4A93 bitmap prefix. */
                unsigned gateway=0,bitmap=0;
                n=0;
                while(ph->cpu.pc!=0xba4au && n++<10000u) {
                    /* The enclosing $D961 inline helper owns the saved
                     * one-byte descriptor $86. This fixture starts below
                     * that call, so seed its shadow stack before returning. */
                    if(ph->cpu.pc==0xd9c1u) {
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2301,0));
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2302,0x86));
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2303,1));
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x20d6,4));
                    }
                    if(ph->cpu.pc==0xdae9u) {
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x20ba,1));
                        ph->cpu.x=0;
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x29b3,0));
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x29bb,0));
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2963,0));
                    }
                    if(ph->cpu.pc==0xdb02u) ++gateway;
                    if(ph->cpu.pc==0x4a93u) ++bitmap;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP direct bitmap stop pc=%04x sp=%02x n=%u rr=%d gateway=%u bitmap=%u mpr6=%02x\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr,gateway,bitmap,ph->bus.mpr[6]);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<10000u && gateway==1 && bitmap==1 &&
                    ph->cpu.sp==0xe7u && ph->bus.mpr[6]==0x6au &&
                    startup_read(&(StartupBus){&ph->bus,false},0x4aa6)==1 &&
                    startup_read(&(StartupBus){&ph->bus,false},0x4aa7)==0x48);
                /* The $4A93 caller enters the shared bitmap with a
                 * different saved pointer and bank. Follow the clocked
                 * transfer and inline decoder through the first rectangle. */
                unsigned transfers=0,rectangles=0;
                n=0;
                while(ph->cpu.pc!=0xba74u && n++<10000u) {
                    if(ph->cpu.pc==0xba4au) ++transfers;
                    if(ph->cpu.pc==0xb8c3u) ++rectangles;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP bitmap resume stop pc=%04x sp=%02x n=%u rr=%d mpr6=%02x\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr,ph->bus.mpr[6]);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<10000u && transfers==1 && rectangles==1 &&
                    ph->cpu.sp==0xe6u && ph->bus.mpr[6]==0x6au &&
                    startup_jp_stack_word(&ph->bus,0x2001,0x4aa5));
                /* Continue through the nested $BAC5 -> $B8DF row call.
                 * The direct $4A93 path retains bank $6A and raw $4AA5. */
                unsigned rows=0, row_returns=0;
                n=0;
                while(ph->cpu.pc!=0xbac8u && n++<10000u) {
                    if(ph->cpu.pc==0xb8dfu) {
                        ++rows;
                        assert(ph->cpu.sp==0xe2u && ph->bus.mpr[6]==0x6au);
                        assert(startup_jp_stack_word(&ph->bus,0x21e3,0xbac7));
                        assert(startup_jp_stack_word(&ph->bus,0x21e5,0xba85));
                        assert(theron_v1_startup_b920_row_owns(&ph->bus,&ph->cpu));
                    }
                    if(ph->cpu.pc==0xb91fu) ++row_returns;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP row stop pc=%04x sp=%02x n=%u rr=%d mpr6=%02x\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr,ph->bus.mpr[6]);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<10000u && rows==1 && row_returns==1 &&
                    ph->cpu.sp==0xe4u && ph->bus.mpr[6]==0x6au);
                /* The row RTS resumes $BAC8; the horizontal writer
                 * receives $BACE above $BA85 on this direct caller. */
                unsigned horizontal=0;
                n=0;
                while(ph->cpu.pc!=0xbae5u && n++<100u) {
                    if(ph->cpu.pc==0xbacd) ++horizontal;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP horizontal stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100u && horizontal==1 && ph->cpu.sp==0xe2u &&
                    startup_jp_stack_word(&ph->bus,0x21e3,0xbace) &&
                    startup_jp_stack_word(&ph->bus,0x21e5,0xba85));
                /* Execute through the first writer instruction. */
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==0xbae6u);
                unsigned writer_return=0,caller_return=0;
                n=0;
                while(ph->cpu.pc!=0xba86u && n++<4000000u) {
                    if(ph->cpu.pc==0xbae4u) ++writer_return;
                    if(ph->cpu.pc==0xbacfu) ++caller_return;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP writer stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && writer_return==1 && caller_return==10 &&
                    ph->cpu.sp==0xe6u && ph->bus.mpr[6]==0x6au);
                unsigned records_end=0;
                n=0;
                while(ph->cpu.pc!=0xbab4u && n++<4000000u) {
                    if(ph->cpu.pc==0xba86u) ++records_end;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP record stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && records_end==1 && ph->cpu.sp==0xe7u &&
                    ph->bus.mpr[6]==0x6au);
                /* The final TII and JMP enter the source dispatch with
                 * the direct $4AA5 far return at the top of the stack. */
                unsigned end=0,helper=0;
                uint8_t offset=0;
                n=0;
                while(ph->cpu.pc!=0x59b6u && n++<100u) {
                    if(ph->cpu.pc==0xbab4u) ++end;
                    if(ph->cpu.pc==0x59a3u) {
                        ++helper;
                        offset=ph->cpu.a;
                        assert(ph->cpu.sp==0xe7u &&
                            startup_jp_stack_word(&ph->bus,0x2001,0x4aa5) &&
                            startup_jp_stack_word(&ph->bus,0x21ea,0x4621));
                    }
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP outline end stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100u && end==1 && helper==1 && ph->cpu.sp==0xe9u &&
                    probe->startup_ba_dispatch &&
                    startup_jp_stack_word(&ph->bus,0x2003,(uint16_t)(0x4aa5u+offset)));
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==0x4aabu && ph->cpu.sp==0xe9u &&
                    !probe->startup_ba_dispatch && startup_jp_eq(&ph->bus,0x4aab,0x60));
                n=0;
                while(ph->cpu.pc!=0xdb07u && n++<20u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP direct return stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<20u && ph->cpu.sp==0xeeu && ph->bus.mpr[6]==0x6au);
                /* The next bitmap selects a descriptor from the live
                 * coordinate table before its far JSR at $DB25. */
                unsigned select=0;
                n=0;
                while(ph->cpu.pc!=0xdb25u && n++<1000u) {
                    if(ph->cpu.pc==0xdb0fu) ++select;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP repeat stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<1000u && select>=1 && ph->cpu.sp==0xeeu &&
                    ph->bus.mpr[6]==0x6au && ph->cpu.a==0x0bu && ph->cpu.x==0x1cu);
                /* The next descriptor uses the same bitmap gateway but
                 * retains a distinct adjusted return at $DB29. */
                unsigned second_gateway=0,second_bitmap=0,second_return=0;
                n=0;
                while(ph->cpu.pc!=0xdb2au && n++<4000000u) {
                    if(ph->cpu.pc==0xdb25u) ++second_gateway;
                    if(ph->cpu.pc==0x4a93u) ++second_bitmap;
                    if(ph->cpu.pc==0x4622u) {
                        ++second_return;
                        assert(ph->cpu.sp==0xebu &&
                            startup_jp_stack_word(&ph->bus,0x21edu,0xdb29u));
                    }
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP second bitmap stop pc=%04x sp=%02x n=%u rr=%d mpr6=%02x\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr,ph->bus.mpr[6]);
                    if(rr!=THERON_BOOT_BRIDGE_STEP) {
                        for(unsigned k=1;k<=4;k++) fprintf(stderr,"zp%u=%02x ",k,startup_read(&(StartupBus){&ph->bus,false},0x2000+k));
                        fprintf(stderr,"\n");
                        for(unsigned k=0xea;k<=0xff;k++) fprintf(stderr,"%02x ",startup_read(&(StartupBus){&ph->bus,false},0x2100+k));
                        fprintf(stderr,"\n");
                    }
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<4000000u && second_gateway==1 && second_bitmap==1 &&
                    second_return==1 && ph->cpu.sp==0xeeu && ph->bus.mpr[6]==0x6au);
                /* The third bitmap descriptor selects bank $6C. */
                unsigned third_call=0;
                n=0;
                while(ph->cpu.pc!=0xd13fu && n++<100u) {
                    if(ph->cpu.pc==0xdb2cu) ++third_call;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP third bitmap stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100u && third_call==1 && ph->cpu.sp==0xe9u &&
                    ph->bus.mpr[6]==0x6cu &&
                    startup_jp_stack_word(&ph->bus,0x21ea,0x4621) &&
                    startup_jp_eq(&ph->bus,0x21ec,0x6a) &&
                    startup_jp_stack_word(&ph->bus,0x21ed,0xdb30u));
                /* Execute the inline helper and four source table pairs. */
                unsigned inline_return=0;
                n=0;
                while(ph->cpu.pc!=0xd15bu && n++<1000u) {
                    if(ph->cpu.pc==0xd143u) ++inline_return;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D13F stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<1000u && inline_return==1 && ph->cpu.sp==0xe7u &&
                    ph->bus.mpr[6]==0x6cu &&
                    startup_jp_stack_word(&ph->bus,0x21e8,0x4577u) &&
                    startup_jp_stack_word(&ph->bus,0x21ea,0x4621u));
                /* The first rectangle's BSR enters the $D1A2 setup
                 * with its raw return above the inline trampoline. */
                n=0;
                while(ph->cpu.pc!=0xd1a6u && n++<10u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D15B stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<10u && ph->cpu.sp==0xe5u && ph->cpu.x==0x37u &&
                    ph->cpu.a==4u && ph->bus.mpr[6]==0x6cu &&
                    startup_jp_stack_word(&ph->bus,0x21e6,0xd15cu) &&
                    startup_jp_stack_word(&ph->bus,0x21e8,0x4577u));
                n=0;
                unsigned returned=0;
                while(ph->cpu.pc!=0xd1b2u && n++<1000u) {
                    if(ph->cpu.pc==0xd1aau) ++returned;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D1A6 stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<1000u && returned==1 && ph->cpu.sp==0xe3u &&
                    ph->bus.mpr[6]==0x6cu &&
                    startup_jp_stack_word(&ph->bus,0x21e4,0x4577u) &&
                    startup_jp_stack_word(&ph->bus,0x21e6,0xd15cu));
                uint8_t src_lo=startup_read(&(StartupBus){&ph->bus,false},0x208c),
                    src_hi=startup_read(&(StartupBus){&ph->bus,false},0x208d);
                /* Poison only the destination in this controlled case. The
                 * transfer payload still comes from the live mapped fixture. */
                uint8_t before=startup_read(&(StartupBus){&ph->bus,false},0x20b9),
                    after=startup_read(&(StartupBus){&ph->bus,false},0x20bc);
                if(poison_tii) {
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x20ba,(uint8_t)~src_lo));
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x20bb,(uint8_t)~src_hi));
                }
                n=0;
                while(ph->cpu.pc!=0xd1c9u && n++<1000u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D1B2 stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<1000u && ph->cpu.sp==0xe3u && !probe->tia.active &&
                    startup_read(&(StartupBus){&ph->bus,false},0x20ba)==src_lo &&
                    startup_read(&(StartupBus){&ph->bus,false},0x20bb)==src_hi &&
                    startup_read(&(StartupBus){&ph->bus,false},0x20b9)==before &&
                    startup_read(&(StartupBus){&ph->bus,false},0x20bc)==after &&
                    startup_read(&(StartupBus){&ph->bus,false},0xd1d1)==0x49 &&
                    startup_read(&(StartupBus){&ph->bus,false},0xd1d2)==0x72 &&
                    startup_read(&(StartupBus){&ph->bus,false},0xd1eb)==0x37 &&
                    startup_read(&(StartupBus){&ph->bus,false},0xd1ec)==0x72);
                /* Follow the mapper and local BSR through the next JSR.
                 * The mapper reads live $27A1 and writes $2007. */
                uint8_t mapped=startup_read(&(StartupBus){&ph->bus,false},0x27a1);
                unsigned mapper_calls=0,local_calls=0;
                n=0;
                while(ph->cpu.pc!=0xd0eau && n++<30u) {
                    if(ph->cpu.pc==0x43bfu) ++mapper_calls;
                    if(ph->cpu.pc==0xd1e5u) ++local_calls;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D1C9 stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<30u && mapper_calls==1 && local_calls==1 &&
                    ph->cpu.sp==0xdfu && ph->cpu.a==mapped &&
                    startup_read(&(StartupBus){&ph->bus,false},0x2007)==mapped &&
                    startup_jp_stack_word(&ph->bus,0x21e0,0xd1e7u) &&
                    startup_jp_stack_word(&ph->bus,0x21e2,0xd1cdu) &&
                    startup_jp_stack_word(&ph->bus,0x21e4,0x4577u));
                /* Exercise the nonzero decimal path under the live selected
                 * caller frame as well as the existing unmodified case. */
                if(poison_tii) {
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x208a,0x14));
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x208b,0));
                }
                uint16_t value=(uint16_t)(
                    startup_read(&(StartupBus){&ph->bus,false},0x208a) |
                    ((unsigned)startup_read(&(StartupBus){&ph->bus,false},0x208b)<<8));
                n=0;
                while(ph->cpu.pc!=0xd12au && ph->cpu.pc!=0xd13eu && n++<200u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D0EA stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                if(value>9999u) value=9999u;
                assert(n<200u && startup_jp_stack_word(&ph->bus,0x21e0,0xd1e7u) &&
                    startup_jp_stack_word(&ph->bus,0x21e2,0xd1cdu));
                if(value) {
                    assert(ph->cpu.pc==0xd12au && ph->cpu.sp==0xdeu &&
                        ph->cpu.a==10u && ph->cpu.x==(uint8_t)value &&
                        ph->cpu.y==(uint8_t)(value>>8));
                } else {
                    assert(ph->cpu.pc==0xd13eu && ph->cpu.sp==0xdfu &&
                        startup_read(&(StartupBus){&ph->bus,false},0x27f6)==0x30u);
                }
                unsigned divides=0;
                bool selected_frame=false, selected_seen=false;
                static const uint8_t selected_outer[]={0x77,0x45,0x21,0x46,0x69,0x04,0x42,0x3f,0x40};
                uint8_t saved_outer[sizeof selected_outer];
                n=0;
                while(ph->cpu.pc!=0xd13eu && n++<20000u) {
                    if(ph->cpu.pc==0x5a74u) {
                        ++divides;
                        if(poison_tii && !selected_frame) {
                            /* The live selected display caller has the same
                             * inner return but a different enclosing far frame. */
                            for(unsigned j=0;j<sizeof selected_outer;j++) {
                                saved_outer[j]=startup_read(&(StartupBus){&ph->bus,false},
                                    (uint16_t)(0x21e8u+j));
                                assert(theron_v1_scene_cold_bus_write(&ph->bus,
                                    (uint16_t)(0x21e8u+j),selected_outer[j]));
                            }
                            selected_frame=true; selected_seen=true;
                            assert(startup_jp_display_divide_frame(&ph->bus) &&
                                !startup_jp_d1a6_frame(&ph->bus) &&
                                startup_jp_display_wrapper_frame(&ph->bus));
                            TheronV1ColdCpu copy=ph->cpu; unsigned cycles=0;
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21ec,0x68));
                            assert(!startup_jp_display_divide_step(&ph->bus,&copy,&cycles,false));
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21ec,0x69));
                            assert(startup_jp_display_divide_frame(&ph->bus));
                            assert(startup_jp_display_divide_step(&ph->bus,&copy,&cycles,false) &&
                                copy.pc==0x5a76u && cycles==2u);
                        }
                    }
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP divide stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<20000u && ph->cpu.sp==0xdfu &&
                    (!poison_tii || selected_seen) &&
                    (value?divides>0u:divides==0u));
                char digits[5];
                snprintf(digits,sizeof digits,"%4u",(unsigned)value);
                for(unsigned j=0;j<4;j++)
                    assert(startup_read(&(StartupBus){&ph->bus,false},
                        (uint16_t)(0x27f3u+j))==(uint8_t)digits[j]);
                assert(startup_read(&(StartupBus){&ph->bus,false},0x27f7)==0);
                /* Return through the real BSR frame, then enter the
                 * next wrapper with its inline descriptor intact. */
                n=0;
                while(ph->cpu.pc!=0x5e3au && n++<4u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP D13E stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n==2u && ph->cpu.sp==0xdfu &&
                    startup_jp_stack_word(&ph->bus,0x21e0,0xd1eau) &&
                    startup_jp_stack_word(&ph->bus,0x21e2,0xd1cdu) &&
                    startup_jp_stack_word(&ph->bus,0x21e4,0x4577u));
                n=0;
                unsigned helper_seen=0,mapper_seen=0;
                while(ph->cpu.pc!=0xa47du && n++<100u) {
                    if(ph->cpu.pc==0x5981u) ++helper_seen;
                    if(ph->cpu.pc==0x44fbu) ++mapper_seen;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP display wrapper stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100u && helper_seen==1u && mapper_seen==1u &&
                    ph->cpu.sp==0xd9u && ph->bus.mpr[5]==0x71u &&
                    startup_jp_stack_word(&ph->bus,0x21da,0x5e51u) &&
                    startup_jp_stack_word(&ph->bus,0x21e2,0xd1cdu) &&
                    startup_jp_stack_word(&ph->bus,0x2001,0xd1eau) &&
                    startup_jp_stack_word(&ph->bus,0x2003,0x5e3du));
                uint8_t tiles[24];
                for(unsigned j=0;j<24;j++) {
                    tiles[j]=startup_read(&(StartupBus){&ph->bus,false},(uint16_t)(0x208eu+j));
                    if(poison_tii) assert(theron_v1_scene_cold_bus_write(&ph->bus,
                        (uint16_t)(0x2f2cu+j),(uint8_t)~tiles[j]));
                }
                uint8_t tile_before=startup_read(&(StartupBus){&ph->bus,false},0x2f2b),
                    tile_after=startup_read(&(StartupBus){&ph->bus,false},0x2f44);
                uint8_t x=ph->cpu.x,y=ph->cpu.y;
                n=0;
                while(ph->cpu.pc!=0xa421u && n++<100u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP A47D stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100u && ph->cpu.sp==0xd9u && !probe->tia.active &&
                    ph->cpu.x==x && ph->cpu.y==y &&
                    startup_read(&(StartupBus){&ph->bus,false},0x209d)==x &&
                    startup_read(&(StartupBus){&ph->bus,false},0x209e)==y &&
                    startup_read(&(StartupBus){&ph->bus,false},0x2f2b)==tile_before &&
                    startup_read(&(StartupBus){&ph->bus,false},0x2f44)==tile_after);
                for(unsigned j=0;j<24;j++)
                    assert(startup_read(&(StartupBus){&ph->bus,false},
                        (uint16_t)(0x2f2cu+j))==tiles[j]);
                /* Run the same glyph loop with the selected display frame.
                 * The nested $A407 helper and final RTS retain the live stack. */
                unsigned helper_calls=0;
                n=0;
                while(ph->cpu.pc!=0x5e52u && n++<20000u) {
                    if(ph->cpu.pc==0xa407u) ++helper_calls;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP A421 stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<20000u && ph->cpu.sp==0xdbu &&
                    helper_calls>0 && startup_jp_stack_word(&ph->bus,0x21e2,0xd1cdu));
                /* The next JSR reuses the popped return slot. Follow the
                 * extra glyph until its next nested call or its RTS. */
                n=0;
                while(ph->cpu.pc!=0x5e55u && ph->cpu.pc!=0xa120u &&
                      ph->cpu.pc!=0xa415u && n++<200u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP 5E52 stop pc=%04x sp=%02x n=%u rr=%d\n",
                        ph->cpu.pc,ph->cpu.sp,n,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<200u);
                if(ph->cpu.pc==0x5e55u) assert(ph->cpu.sp==0xdbu);
                else assert(ph->cpu.sp==0xd6u &&
                    startup_jp_stack_word(&ph->bus,0x21d7,
                        ph->cpu.pc==0xa120u?0xa4aau:0xa4b8u));
                if(selected_frame) {
                    assert(ph->cpu.pc==0xa120u && ph->cpu.sp==0xd6u &&
                        gr_nested_glyph_frame(&ph->bus,true,0xd9u));
                    uint8_t lo=startup_read(&(StartupBus){&ph->bus,false},0x2093),
                        hi=startup_read(&(StartupBus){&ph->bus,false},0x2094),
                        neighbor=startup_read(&(StartupBus){&ph->bus,false},0x2097);
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2095,(uint8_t)~lo));
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,0x2096,(uint8_t)~hi));
                    n=0;
                    while(ph->cpu.pc!=0xa144u && n++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP nested display stop pc=%04x sp=%02x n=%u rr=%d\n",
                            ph->cpu.pc,ph->cpu.sp,n,rr);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(n<100u && ph->cpu.sp==0xd6u && !probe->tia.active &&
                        startup_read(&(StartupBus){&ph->bus,false},0x2095)==lo &&
                        startup_read(&(StartupBus){&ph->bus,false},0x2096)==hi &&
                        startup_read(&(StartupBus){&ph->bus,false},0x2097)==neighbor);
                    /* Follow the actual glyph selection to the BIOS
                     * transfer or compact-output boundary. */
                    n=0;
                    while(ph->cpu.pc!=0xa190u && ph->cpu.pc!=0xa2b6u && n++<100u) {
                        probe->remaining=0;
                        TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                            "JP A144 stop pc=%04x sp=%02x n=%u rr=%d\n",
                            ph->cpu.pc,ph->cpu.sp,n,rr);
                        assert(rr==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(n<100u && ph->cpu.sp==0xd6u);
                    if(ph->cpu.pc==0xa190u) {
                        uint8_t pair[2]={
                            startup_read(&(StartupBus){&ph->bus,false},0x411d),
                            startup_read(&(StartupBus){&ph->bus,false},0x411e)};
                        uint8_t before=startup_read(&(StartupBus){&ph->bus,false},0x2f53),
                            after=startup_read(&(StartupBus){&ph->bus,false},0x2f74);
                        if(poison_tii) for(unsigned j=0;j<32;j++)
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,
                                (uint16_t)(0x2f54u+j),(uint8_t)~pair[j&1u]));
                        n=0;
                        while(ph->cpu.pc!=0xe060u && n++<20u) {
                            probe->remaining=0;
                            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            assert(rr==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(n<20u && ph->cpu.sp==0xd4u && !probe->tia.active &&
                            startup_jp_stack_word(&ph->bus,0x21d5,0xa199u));
                        for(unsigned j=0;j<32;j++)
                            assert(startup_read(&(StartupBus){&ph->bus,false},
                                (uint16_t)(0x2f54u+j))==pair[j&1u]);
                        assert(startup_read(&(StartupBus){&ph->bus,false},0x2f53)==before &&
                            startup_read(&(StartupBus){&ph->bus,false},0x2f74)==after);
                        /* Firmware is optional for this original-disc test.
                         * The font binder authenticates the extracted bitmap. */
                        const char *cardpath=getenv("FIRESTAFF_THERON_SYSCARD3_RAW");
                        if(cardpath) {
                            FILE *cardfile=fopen(cardpath,"rb");
                            assert(cardfile && !fseek(cardfile,0,SEEK_END));
                            long size=ftell(cardfile);
                            assert(size==THERON_V1_JP_SYSTEM_CARD_SIZE &&
                                !fseek(cardfile,0,SEEK_SET));
                            uint8_t *card=malloc((size_t)size);
                            assert(card && fread(card,1,(size_t)size,cardfile)==(size_t)size);
                            fclose(cardfile);
                            TheronV1JpFontAsset font={0};
                            assert(theron_v1_jp_font_asset_bind(&font,card+512u+0x10000u,
                                THERON_V1_JP_FONT_BYTES));
                            ph->bus.jp_font=&font;
                            unsigned cycles=0;
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21d5,0));
                            assert(theron_v1_native_loaded_entry_step(&ph->bus,&ph->cpu,
                                &cycles)==THERON_LOADED_ENTRY_INVALID);
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21d5,0x99));
                            n=0;
                            while(ph->cpu.pc!=0xa19au && n++<30000u) {
                                probe->remaining=0;
                                TheronV1BootBridgeResult rr=
                                    theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                    "JP BIOS stop pc=%04x sp=%02x n=%u rr=%d\n",
                                    ph->cpu.pc,ph->cpu.sp,n,rr);
                                assert(rr==THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(n<30000u && ph->cpu.sp==0xd6u &&
                                ph->bus.mpr[5]==0x71u && ph->bus.mpr[6]==0x6cu);
                            /* The selected caller resumes at $A19A and
                             * expands the bitmap before its $A357 JSR. */
                            uint8_t count=startup_read(&(StartupBus){&ph->bus,false},0x2008);
                            n=0;
                            while(ph->cpu.pc!=0xa357u && n++<30000u) {
                                probe->remaining=0;
                                TheronV1BootBridgeResult rr=
                                    theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                    "JP normalize stop pc=%04x sp=%02x n=%u rr=%d\n",
                                    ph->cpu.pc,ph->cpu.sp,n,rr);
                                assert(rr==THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(n<30000u && ph->cpu.sp==0xd4u &&
                                startup_jp_stack_word(&ph->bus,0x21d5,0xa238u) &&
                                startup_read(&(StartupBus){&ph->bus,false},0x2008)==
                                    (uint8_t)(count-1u));
                            /* The selected first tile calls the VDC setup
                             * with its own live $A238 return word. */
                            assert(gr_jp_tile_call_frame(&ph->bus,0xd9u));
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21d5,0));
                            assert(!gr_jp_tile_call_frame(&ph->bus,0xd9u));
                            assert(theron_v1_scene_cold_bus_write(&ph->bus,0x21d5,0x38));
                            unsigned transfers=0;
                            n=0;
                            while(ph->cpu.pc!=0xa239u && n++<30000u) {
                                if(ph->cpu.pc==0xa37du || ph->cpu.pc==0xa386u ||
                                   ph->cpu.pc==0xa3e9u || ph->cpu.pc==0xa3f2u)
                                    ++transfers;
                                probe->remaining=0;
                                TheronV1BootBridgeResult rr=
                                    theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                    "JP tile stop pc=%04x sp=%02x n=%u rr=%d\n",
                                    ph->cpu.pc,ph->cpu.sp,n,rr);
                                assert(rr==THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(n<30000u && transfers>=3u && ph->cpu.sp==0xd6u &&
                                !probe->tia.active);
                            /* The first tile returns to $A239. Its
                             * address helper precedes a second tile call. */
                            unsigned helpers=0, tiles=0;
                            n=0;
                            while(ph->cpu.pc!=0xa242u && n++<30000u) {
                                if(ph->cpu.pc==0xa3fbu) ++helpers;
                                if(ph->cpu.pc==0xa357u) {
                                    ++tiles;
                                    assert(startup_jp_stack_word(&ph->bus,0x21d5,0xa241u));
                                }
                                probe->remaining=0;
                                TheronV1BootBridgeResult rr=
                                    theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                                    "JP A239 stop pc=%04x sp=%02x n=%u rr=%d\n",
                                    ph->cpu.pc,ph->cpu.sp,n,rr);
                                assert(rr==THERON_BOOT_BRIDGE_STEP);
                            }
                            assert(n<30000u && helpers==1u && tiles==1u &&
                                ph->cpu.sp==0xd6u && !probe->tia.active);
                            ph->bus.jp_font=NULL;
                            free(card);
                        }
                    }
                    for(unsigned j=0;j<sizeof selected_outer;j++)
                        assert(theron_v1_scene_cold_bus_write(&ph->bus,
                            (uint16_t)(0x21e8u+j),saved_outer[j]));
                }
                free(vdc);
                for(unsigned j=0;j<5;j++)
                    assert(theron_v1_scene_cold_bus_write(&ph->bus,modified[j],saved_code[j]));
            }
            if(second==1) {
                /* The second outline's terminator branches to $4E7E.
                 * Follow the real far return and resume its saved caller. */
                ram[0xba]=1; ram[0xbb]=3;
                n=0;
                while(ph->cpu.pc!=0xda2fu && n++<40u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "JP restore fail rr=%d pc=%04x sp=%02x mpr6=%02x phase=%u restore=%u resume=%u\n",
                        rr,ph->cpu.pc,ph->cpu.sp,ph->bus.mpr[6],probe->startup_phase,
                        probe->startup_low_jp_restore,probe->startup_low_jp_resume);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<40 && ph->cpu.sp==0xee && ph->bus.mpr[6]==0x6a);
                assert(!probe->startup_low_jp_restore &&
                    !probe->startup_low_jp_resume && probe->startup_phase==START_IDLE);
                /* The resumed caller's next far JSR re-enters the
                 * bank-$68 outline with its own adjusted return. */
                n=0;
                while(ph->cpu.pc!=0x4e2cu && n++<100u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==
                        THERON_BOOT_BRIDGE_STEP);
                }
                assert(n<100 && ph->cpu.sp==0xe9 && ph->bus.mpr[6]==0x6a &&
                    ram[0x1ed]==0x33 && ram[0x1ee]==0xda);
            }
            free(probe);
        }
        for(unsigned second=0;second<2;second++) {
            host.cpu=saved; memcpy(host.bus.mpr,saved_mpr,8); memcpy(ram,saved_ram,8192);
            ram[0x8a]=(uint8_t)second;
            count=0;
            while(host.cpu.pc!=0xb920 && count++<30u) {
                assert(theron_v1_startup_4e3b_step(&host.bus,&host.cpu,&cycles) && cycles);
            }
            assert(count<30 && host.cpu.sp==0xe7 && host.bus.mpr[5]==0x70 &&
                host.bus.mpr[6]==0x69 && ram[0x1e8]==(second?0x4f:0x41) &&
                ram[0x1e9]==0x4e);
            Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
            TheronV1HostLineClock line={0}; TheronV1HostAudioClockBridge clock={0};
            TheronV1AdpcmSchedule audio={0}; TheronV1VdcDisplayClock display={0};
            uint8_t control=0;
            theron_v1_vdc_device_init(vdc);
            assert(theron_v1_vdc_display_frame_begin(&display,vdc));
            assert(theron_v1_adpcm_schedule_init(&audio,44100));
            assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
            assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
            TheronV1NativeLoadedTia tia={0};
            uint8_t source[21]; memcpy(source,ram+0xa7,21);
            cd[8u*8192u+0x1920u]^=1;
            assert(!theron_v1_startup_b920_begin(&tia,&host.bus,&host.cpu,3));
            cd[8u*8192u+0x1920u]^=1;
            assert(theron_v1_startup_b920_begin(&tia,&host.bus,&host.cpu,3));
            TheronV1NativeTiaResult tr;
            do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
            while(tr==THERON_NATIVE_TIA_STEP);
            assert(tr==THERON_NATIVE_TIA_DONE && host.cpu.pc==0xb927 &&
                line.master.elapsed_master==(17u+6u*21u)*3u &&
                !memcmp(source,ram+0xf2c,21));
            assert(theron_v1_startup_b920_call(&host.bus,&host.cpu,&cycles) && cycles==7);
            count=0;
            while(host.cpu.pc!=0xb92a && count++<40u) {
                /* $BA4A shares $5981 with $B920, but must never
                 * claim this bitmap caller after the JSR is consumed. */
                assert(!theron_v1_startup_ba4a_owns(&host.bus,&host.cpu));
                assert(theron_v1_startup_b920_inline_step(&host.bus,&host.cpu,&cycles) && cycles);
            }
            assert(count<40 && host.cpu.sp==0xe7);
            TheronV1ColdCpu bitmap_start=host.cpu;
            count=0;
            while(host.cpu.pc!=0xb8c3 && count++<30u)
                assert(theron_v1_startup_b92a_step(&host.bus,&host.cpu,&cycles) && cycles);
            assert(count<30 && host.cpu.sp==0xe5 &&
                ram[0x1e6]==0x45 && ram[0x1e7]==0xb9);
            count=0;
            while(host.cpu.pc!=0xb946 && count++<40u)
                assert(theron_v1_startup_b8c3_rect_step(&host.bus,&host.cpu,&cycles) && cycles);
            assert(count<40 && host.cpu.sp==0xe7);
            count=0;
            while(host.cpu.pc!=0xb948 && count++<1000u) {
                if(host.cpu.pc==0xb8f8 || host.cpu.pc==0xb90c) {
                    assert(theron_v1_startup_b920_row_tii(&tia,&host.bus,&host.cpu,3));
                    do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
                    while(tr==THERON_NATIVE_TIA_STEP);
                    assert(tr==THERON_NATIVE_TIA_DONE);
                } else assert(theron_v1_startup_b920_row_step(&host.bus,&host.cpu,&cycles) && cycles);
            }
            assert(count<1000 && host.cpu.sp==0xe7);
            while(host.cpu.pc!=0xb952 && count++<1010u)
                assert(theron_v1_startup_b920_row_step(&host.bus,&host.cpu,&cycles) && cycles);
            assert(host.cpu.pc==0xb952);
            assert(theron_v1_startup_b920_row_tii(&tia,&host.bus,&host.cpu,3));
            do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
            while(tr==THERON_NATIVE_TIA_STEP);
            assert(tr==THERON_NATIVE_TIA_DONE && host.cpu.pc==0xb959);
            TheronV1ColdCpu row_end=host.cpu; uint8_t row_ram[8192]; memcpy(row_ram,ram,8192);
            host.cpu=bitmap_start; host.cpu.pc=0xb937; host.cpu.p|=2;
            ram[1]=second?0x4f:0x41; ram[2]=0x4e;
            ram[3]=0x2a; ram[4]=0xb9;
            assert(theron_v1_startup_b92a_step(&host.bus,&host.cpu,&cycles) &&
                host.cpu.pc==0xb985 && cycles==4);
            memcpy(source,ram+0xf2c,21);
            assert(theron_v1_startup_b985_tii(&tia,&host.bus,&host.cpu,3));
            do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
            while(tr==THERON_NATIVE_TIA_STEP);
            assert(tr==THERON_NATIVE_TIA_DONE && host.cpu.pc==0xb98c &&
                !memcmp(source,ram+0xa7,21));
            assert(theron_v1_startup_b985_step(&host.bus,&host.cpu,&cycles) && cycles==2);
            assert(theron_v1_startup_b985_step(&host.bus,&host.cpu,&cycles) &&
                cycles==4 && host.cpu.pc==0x59a3 && host.cpu.a==6);
            TheronV1SelectedBitmapSource bitmap;
            TheronV1SelectedRectAddressSource rect;
            assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,&bitmap));
            assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,&rect));
            count=0;
            while(host.cpu.pc!=0x4e47 && host.cpu.pc!=0x4e55 && count++<30u)
                assert(theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&host.bus,&host.cpu,&cycles) && cycles);
            assert(count<30 && host.cpu.sp==0xe9 &&
                host.cpu.pc==(second?0x4e55:0x4e47));
            assert(theron_v1_startup_4e3b_step(&host.bus,&host.cpu,&cycles));
            if(second) {
                assert(host.cpu.pc==0x4e57 && host.cpu.a==2);
                assert(theron_v1_startup_4e3b_step(&host.bus,&host.cpu,&cycles));
                assert(host.cpu.pc==0xba4a && host.cpu.sp==0xe7 &&
                    ram[0x1e8]==0x59 && ram[0x1e9]==0x4e);
                assert(theron_v1_startup_ba4a_tii(&tia,&host.bus,&host.cpu,3));
                do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
                while(tr==THERON_NATIVE_TIA_STEP);
                assert(tr==THERON_NATIVE_TIA_DONE && host.cpu.pc==0xba51);
                count=0;
                while(host.cpu.pc!=0xba56 && count++<40u)
                    assert(theron_v1_startup_ba4a_step(&host.bus,&host.cpu,&cycles) && cycles);
                assert(count<40 && host.cpu.sp==0xe7 && host.cpu.x==2 && host.cpu.y==0x14);
                assert(theron_v1_startup_ba56_owns(&host.bus,&host.cpu));
                ram[3]^=1;
                assert(!theron_v1_startup_ba56_owns(&host.bus,&host.cpu));
                ram[3]^=1;
                count=0;
                while(host.cpu.pc!=0xb8c3 && count++<40u)
                    assert(theron_v1_startup_ba56_step(&host.bus,&host.cpu,&cycles) && cycles);
                assert(count<40 && host.cpu.sp==0xe4 &&
                    ram[0x1e5]==0x73 && ram[0x1e6]==0xba &&
                    ram[0x1e7]==0x05 &&
                    ram[0xb1]==0x02 && ram[0xaf]==0x14);
                assert(theron_v1_startup_b8c3_rect_owns(&host.bus,&host.cpu));
                ram[0x1e5]^=1;
                assert(!theron_v1_startup_b8c3_rect_owns(&host.bus,&host.cpu));
                ram[0x1e5]^=1;
                count=0;
                while(host.cpu.pc!=0xba74 && count++<40u)
                    assert(theron_v1_startup_b8c3_rect_step(&host.bus,&host.cpu,&cycles) && cycles);
                assert(count<40 && host.cpu.sp==0xe6);
                count=0;
                while(host.cpu.pc!=0xb8df && count++<40u)
                    assert(theron_v1_startup_ba74_step(&host.bus,&host.cpu,&cycles) && cycles);
                assert(count<40 && host.cpu.sp==0xe2 &&
                    ram[0x1e3]==0xc7 && ram[0x1e4]==0xba &&
                    ram[0x1e5]==0x85 && ram[0x1e6]==0xba);
                assert(theron_v1_startup_b920_row_owns(&host.bus,&host.cpu));
                ram[0x1e3]^=1;
                assert(!theron_v1_startup_b920_row_owns(&host.bus,&host.cpu));
                ram[0x1e3]^=1;
                count=0;
                while(host.cpu.pc!=0xbac8 && count++<2000u) {
                    if(host.cpu.pc==0xb8f8 || host.cpu.pc==0xb90c) {
                        assert(theron_v1_startup_b920_row_tii(&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE);
                    } else assert(theron_v1_startup_b920_row_step(&host.bus,&host.cpu,&cycles) && cycles);
                }
                assert(count<2000 && host.cpu.sp==0xe4 &&
                    ram[0x1e5]==0x85 && ram[0x1e6]==0xba);
                count=0;
                while(host.cpu.pc!=0xbae5 && count++<8u)
                    assert(theron_v1_startup_ba74_step(&host.bus,&host.cpu,&cycles) && cycles);
                assert(count<8 && host.cpu.sp==0xe2 &&
                    ram[0x1e3]==0xce && ram[0x1e4]==0xba &&
                    ram[0x1e5]==0x85 && ram[0x1e6]==0xba);
                assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
                    &b.game.scene_main_source));
                unsigned blocks=0,steps=0;
                while(host.cpu.pc!=0xbacf && steps++<20000u) {
                    unsigned off=host.cpu.pc-0xbae5u;
                    if(off==3u || off==12u || off==102u || off==111u) {
                        assert(theron_v1_native_scene_horizontal_transfer_begin(
                            &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(
                            &tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE); ++blocks;
                    } else {
                        assert(theron_v1_native_scene_horizontal_step(
                            &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                            ==THERON_NATIVE_MAIN_STEP && cycles);
                    }
                }
                assert(steps<20000u && blocks>=2u && host.cpu.sp==0xe4);
                assert(!theron_v1_native_scene_horizontal_transfer_begin(
                    &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                count=0;
                while(host.cpu.pc!=0xba86u && count++<20000u) {
                    if(host.cpu.pc>=0xbae5u && host.cpu.pc<0xbb5du) {
                        unsigned off=host.cpu.pc-0xbae5u;
                        if(off==3u || off==12u || off==102u || off==111u) {
                            assert(theron_v1_native_scene_horizontal_transfer_begin(
                                &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                            do { tr=theron_v1_native_loaded_tia_step(
                                &tia,&host.bus,&host.cpu,&clock,1000); }
                            while(tr==THERON_NATIVE_TIA_STEP);
                            assert(tr==THERON_NATIVE_TIA_DONE);
                        } else assert(theron_v1_native_scene_horizontal_step(
                            &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                            ==THERON_NATIVE_MAIN_STEP && cycles);
                    } else assert(theron_v1_native_scene_main_step(
                        &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                        ==THERON_NATIVE_MAIN_STEP && cycles);
                }
                assert(count<20000 && host.cpu.sp==0xe6);
                /* Exercise the vertical continuation using the authentic
                 * caller frame and force a nonempty rectangle. */

                unsigned hblocks=0,vblocks=0,sblocks=0;
                count=0;
                while(host.cpu.pc!=0xba58u && count++<50000u) {
                    assert(startup_ba_vertical_owns(&host.bus,&host.cpu));
                    unsigned pc=host.cpu.pc;
                    if(pc==0xbae8u || pc==0xbaf1u || pc==0xbb4bu || pc==0xbb54u) {
                        assert(theron_v1_native_scene_horizontal_transfer_begin(
                            &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(
                            &tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE); ++hblocks;
                    } else if(pc>=0xbae5u && pc<0xbb5du) {
                        assert(theron_v1_native_scene_horizontal_step(
                            &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                            ==THERON_NATIVE_MAIN_STEP && cycles);
                    } else if(pc==0xbb89u || pc==0xbb92u || pc==0xbbabu || pc==0xbbb4u) {
                        assert(theron_v1_native_scene_vertical_transfer_begin(
                            &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(
                            &tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE); ++vblocks;
                    } else if(pc==0xb8f8u || pc==0xb90cu) {
                        assert(theron_v1_native_scene_surface_transfer_begin(
                            &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(
                            &tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE); ++sblocks;
                    } else if(pc>=0xbb86u && pc<0xbb86u+55u) {
                        assert(theron_v1_native_scene_vertical_step(
                            &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                            ==THERON_NATIVE_MAIN_STEP && cycles);
                    } else assert(theron_v1_native_scene_main_step(
                        &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                        ==THERON_NATIVE_MAIN_STEP && cycles);
                }
                assert(count<50000 && host.cpu.sp==0xe7 && hblocks && vblocks && sblocks);
                count=0;
                while(host.cpu.pc!=0xbab4u && count++<40u) {
                    assert(theron_v1_startup_ba56_owns(&host.bus,&host.cpu));
                    assert(theron_v1_startup_ba56_step(&host.bus,&host.cpu,&cycles) && cycles);
                }
                assert(count<40 && host.cpu.pc==0xbab4u && host.cpu.sp==0xe7);
                uint8_t restored[21]; memcpy(restored,ram+0xf2c,21);
                cd[8u*8192u+0x1ab4u]^=1;
                assert(!theron_v1_native_scene_outline_transfer_begin(
                    &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                cd[8u*8192u+0x1ab4u]^=1;
                assert(theron_v1_native_scene_outline_transfer_begin(
                    &b.game.scene_main_source,&tia,&host.bus,&host.cpu,3));
                do { tr=theron_v1_native_loaded_tia_step(
                    &tia,&host.bus,&host.cpu,&clock,1000); }
                while(tr==THERON_NATIVE_TIA_STEP);
                assert(tr==THERON_NATIVE_TIA_DONE && host.cpu.pc==0xbabbu &&
                    !memcmp(restored,ram+0xa7,21));
                count=0;
                while(host.cpu.pc!=0x4e5fu && count++<20u)
                    assert(theron_v1_native_scene_main_step(
                        &b.game.scene_main_source,&host.bus,&host.cpu,&cycles)
                        ==THERON_NATIVE_MAIN_STEP && cycles);
                assert(count<20 && host.cpu.sp==0xe9 && host.cpu.a==0 && !ram[1] && !ram[2] &&
                    ram[3]==0x5f && ram[4]==0x4e);





            } else {
                assert(host.cpu.pc==0x4e7e);
                assert(theron_v1_startup_4e3b_step(&host.bus,&host.cpu,&cycles));
                assert(host.cpu.pc==0x4f0e && host.cpu.sp==0xe9);
                assert(theron_v1_startup_4f0e_owns(&host.bus,&host.cpu));
                host.cpu.sp=0xf1;
                assert(!theron_v1_startup_4f0e_owns(&host.bus,&host.cpu));
                host.cpu.sp=0xe9;
                uint8_t saved_mpr6=host.bus.mpr[6];
                host.bus.mpr[6]=0x6b;
                assert(!theron_v1_startup_4f0e_owns(&host.bus,&host.cpu));
                host.bus.mpr[6]=saved_mpr6;
                assert(theron_v1_startup_4f0e_step(&host.bus,&host.cpu,&cycles) &&
                    cycles==4 && host.cpu.pc==0x4f10);
                assert(theron_v1_startup_4f0e_step(&host.bus,&host.cpu,&cycles) && cycles==7 &&
                    host.cpu.pc==0x4622 && host.cpu.sp==0xeb);
                b.startup_low_jp_restore=true; b.startup_phase=START_RESTORE;
                count=0;
                while(b.startup_phase==START_RESTORE && count++<20u) {
                    b.remaining=0;
                    bool ok=step_startup_scene(&b,&result);
                    assert(ok && result==THERON_BOOT_BRIDGE_STEP);
                }
                assert(count<20 && host.cpu.pc==0xda27 && host.cpu.sp==0xee &&
                    host.bus.mpr[6]==0x6a && !b.startup_low_jp_restore);
                /* Both outcomes use the restored $6A source and outer frame. */
                TheronV1ColdCpu resumed=host.cpu;
                for(unsigned zero=0;zero<2;zero++) {
                    host.cpu=resumed; b.phase=BOOT_LOADED; b.startup_low_jp_resume=true;
                    ram[0xba]=zero?0:1; ram[0xb9]=0x10; ram[0xbb]=3;
                    unsigned steps=0;
                    while(b.startup_low_jp_resume && steps++<20) {
                        b.remaining=0;
                        assert(theron_v1_startup_da27_step(&host.bus,&host.cpu,&cycles) && cycles);
                        if(host.cpu.pc==0xda2f || host.cpu.pc==0xda5b) b.startup_low_jp_resume=false;
                    }
                    assert(steps<20 && host.cpu.sp==0xee);
                    assert(host.cpu.pc==(zero?0xda5b:0xda2f));
                    if(zero) assert(ram[0xb9]==0xb3);
                    else assert(host.cpu.a==2 && host.cpu.x==3);
                }
                host.cpu=resumed;
                /* The nonzero path calls the same low bitmap from $DA2F. */
                host.cpu=resumed;
                host.cpu.pc=0xda2f; host.cpu.a=2; host.cpu.x=3;
                memset(&b.startup_far,0,sizeof b.startup_far);
                b.startup_low_jp_resume=false; b.startup_phase=START_FAR;
                count=0;
                while(b.startup_phase==START_FAR && count++<100u) {
                    b.remaining=0;
                    assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
                }
                assert(count<100 && host.cpu.pc==0x4e2c && host.cpu.sp==0xe9);
                assert(ram[0x1ed]==0x33 && ram[0x1ee]==0xda);
                assert(theron_v1_startup_4e2c_step(&host.bus,&host.cpu,&cycles));
                host.bus.mpr[6]=0x69; host.cpu.pc=0x4f0e;
                assert(theron_v1_startup_4f0e_step(&host.bus,&host.cpu,&cycles));
                assert(theron_v1_startup_4f0e_step(&host.bus,&host.cpu,&cycles));
                assert(host.cpu.pc==0x4622 && host.cpu.sp==0xeb);
                b.startup_low_jp_restore=true; b.startup_phase=START_RESTORE;
                count=0;
                while(b.startup_phase==START_RESTORE && count++<20u) {
                    b.remaining=0;
                    assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
                }
                assert(count<20 && host.cpu.pc==0xda34 && host.cpu.sp==0xee &&
                    host.bus.mpr[6]==0x6a && b.startup_low_jp_resume);
                ram[0xb9]=0x10;
                count=0;
                while(host.cpu.pc!=0xda5b && count++<10u)
                    assert(theron_v1_startup_da34_step(&host.bus,&host.cpu,&cycles));
                assert(count<10 && ram[0xb9]==0x12);
                for(unsigned branch=0;branch<4;branch++) {
                    host.cpu.pc=0xda5b; host.cpu.x=0; ram[0x977]=branch?1:0;
                    ram[0x97b]=0; ram[0xb9]=branch==1?0:1; ram[0xbb]=3;
                    ram[0xdf3]=branch==3?4:3;
                    count=0;
                    while(host.cpu.pc!=0xdbcf && host.cpu.pc!=0xdade &&
                          host.cpu.pc!=0xda7b && count++<20u)
                        assert(theron_v1_startup_da5b_step(&host.bus,&host.cpu,&cycles));
                    assert(count<20 && host.cpu.pc==
                        (branch==0?0xdbcf:branch==1?0xdade:0xda7b));
                    if(branch>=2) assert(ram[9]==(branch==2?0xb0:0x40));
                }
                /* Exercise the three selected dispatches against the mapped
                 * JP source, including the actual JSR/RTS stack effects. */
                for(unsigned branch=0;branch<4;branch++) {
                    host.cpu=resumed; host.cpu.sp=0xee; host.cpu.x=0;
                    host.cpu.pc=branch==0?0xda7b:branch==1?0xdbcf:0xdade;
                    ram[0xb9]=branch==2?0:2; ram[0xbb]=3;
                    ram[0x96f+3]=0x55;
                    count=0;
                    while(host.cpu.pc!=0x5d97 && host.cpu.pc!=0x4578 &&
                          host.cpu.pc!=0xd961 && host.cpu.pc!=0xdb31 && count++<10u)
                        assert(theron_v1_startup_da7b_step(&host.bus,&host.cpu,&cycles));
                    assert(count<10u);
                    if(branch==0) assert(host.cpu.pc==0x5d97 && host.cpu.sp==0xec &&
                        ram[0x1ed]==0x7d && ram[0x1ee]==0xda);
                    if(branch==0) {
                        memset(&b.startup_far,0,sizeof b.startup_far);
                        b.startup_low_jp_deep=true; b.startup_phase=START_FAR;
                        unsigned n=0;
                        while(b.startup_phase==START_FAR && n++<100u) {
                            b.remaining=0;
                            assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(n<100 && host.cpu.pc==0xddb3 && host.cpu.sp==0xe7 &&
                            host.bus.mpr[6]==0x6e);
                        assert(theron_v1_startup_low_jp_frame(&host.bus,host.cpu.sp,5));
                        ram[0x1ed]^=1;
                        assert(!theron_v1_startup_low_jp_frame(&host.bus,host.cpu.sp,5));
                        ram[0x1ed]^=1;
                        TheronV1StartupDdb3Result dr;
                        n=0;
                        do {
                            dr=theron_v1_startup_ddb3_step(&host.bus,&host.cpu,&cycles,true);
                            assert(dr!=THERON_DDB3_INVALID && ++n<2000u);
                        } while(dr!=THERON_DDB3_RETURN);
                        assert(host.cpu.pc==0x4622 && host.cpu.sp==0xe9);
                        b.startup_phase=START_RESTORE; n=0;
                        while(b.startup_phase==START_RESTORE && n++<20u) {
                            b.remaining=0;
                            assert(step_startup_scene(&b,&result) && result==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(n<20 && host.cpu.pc==0x5d9c && host.cpu.sp==0xec &&
                            host.bus.mpr[6]==0x6a);
                        assert(theron_v1_startup_da7b_return(&host.bus,&host.cpu,&cycles) &&
                            host.cpu.pc==0xda7e && host.cpu.sp==0xee);
                        b.startup_low_jp_deep=false;
                        /* The return resumes the JP caller before its mapper
                         * JSR. Exercise both branches on the original code. */
                        TheronV1ColdCpu after=host.cpu;
                        for(unsigned empty=0;empty<2;empty++) {
                            host.cpu=after; ram[0xba]=empty?0:1;
                            assert(theron_v1_startup_da7e_step(&host.bus,&host.cpu,&cycles) &&
                                cycles==4 && host.cpu.pc==0xda80);
                            assert(theron_v1_startup_da7e_step(&host.bus,&host.cpu,&cycles) &&
                                cycles==(empty?4u:2u) && host.cpu.pc==(empty?0xdab0u:0xda82u));
                            if(!empty) {
                                assert(theron_v1_startup_da7e_step(&host.bus,&host.cpu,&cycles) &&
                                    cycles==7 && host.cpu.pc==0x43bf && host.cpu.sp==0xec);
                                ram[0x1ed]^=1;
                                assert(!theron_v1_startup_da7e_step(&host.bus,&host.cpu,&cycles));
                                ram[0x1ed]^=1;
                                for(unsigned j=0;j<3;j++)
                                    assert(theron_v1_startup_da7e_step(&host.bus,&host.cpu,&cycles));
                                assert(host.cpu.pc==0xda85 && host.cpu.sp==0xee);
                                assert(ram[7]==ram[0x7a1]);
                                /* The first two glyph transfers patch code
                                 * in CD RAM. Run them on the transfer clock. */
                                uint8_t original[4];
                                for(unsigned j=0;j<2;j++) {
                                    assert(theron_v1_scene_cold_bus_read(&host.bus,
                                        (uint16_t)(0xdaa5+j),&original[j]));
                                    assert(theron_v1_scene_cold_bus_read(&host.bus,
                                        (uint16_t)(0xdaac+j),&original[2+j]));
                                }
                                ram[9]=0; ram[0x8a]=0x20; ram[0x8b]=0x11;
                                ram[0x8c]=0x20; ram[0x8d]=0x22;
                                for(unsigned j=0;j<3;j++)
                                    assert(theron_v1_startup_da85_step(&host.bus,&host.cpu,&cycles));
                                assert(host.cpu.pc==0xda8b && ram[9]==1);
                                TheronV1NativeLoadedTia tia={0};
                                Theron_V1_VdcDevice *dv=calloc(1,sizeof *dv);
                                TheronV1VdcDisplayClock dd={0};
                                TheronV1AdpcmSchedule aa={0};
                                TheronV1HostLineClock line={0};
                                TheronV1HostAudioClockBridge clock={0};
                                uint8_t ctl=0;
                                assert(dv);
                                theron_v1_vdc_device_init(dv);
                                assert(theron_v1_vdc_display_frame_begin(&dd,dv));
                                assert(theron_v1_adpcm_schedule_init(&aa,44100));
                                assert(theron_v1_host_line_clock_bind(&line,&dd,&ctl,0,0,scan,NULL));
                                assert(theron_v1_host_audio_clock_bind(&clock,&line,&aa));
                                for(unsigned j=0;j<2;j++) {
                                    assert(theron_v1_startup_da8b_tii(&tia,&host.bus,&host.cpu,3));
                                    TheronV1NativeTiaResult tr;
                                    do { tr=theron_v1_native_loaded_tia_step(
                                        &tia,&host.bus,&host.cpu,&clock,1000); }
                                    while(tr==THERON_NATIVE_TIA_STEP);
                                    assert(tr==THERON_NATIVE_TIA_DONE);
                                }
                                assert(host.cpu.pc==0xda99);
                                uint8_t v;
                                assert(theron_v1_scene_cold_bus_read(&host.bus,0xdaa6,&v) && v==0x11);
                                assert(theron_v1_scene_cold_bus_read(&host.bus,0xdaad,&v) && v==0x22);
                                for(unsigned j=0;j<3;j++)
                                    assert(theron_v1_startup_da99_step(&host.bus,&host.cpu,&cycles));
                                assert(host.cpu.pc==0xdaa0);
                                /* Consume the JP inline descriptor on the
                                 * actual helper stack, then enter its body. */
                                TheronV1ColdCpu glyph_cpu=host.cpu;
                                uint8_t glyph_ram[8192];
                                memcpy(glyph_ram,ram,sizeof glyph_ram);
                                for(unsigned n=0;host.cpu.pc!=0x5e3d && n<40;n++)
                                    assert(theron_v1_startup_low_jp_glyph_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0x5e3d && host.cpu.sp==0xec &&
                                    host.cpu.x==3 && host.cpu.y==4 &&
                                    ram[1]==0xa2 && ram[2]==0xda &&
                                    ram[3]==0x3d && ram[4]==0x5e);
                                /* The low JP wrapper saves MPR5, maps the
                                 * glyph bank, and calls the first tile. */
                                uint8_t glyph_mpr[8];
                                memcpy(glyph_mpr,host.bus.mpr,sizeof glyph_mpr);
                                host.bus.mpr[3]=0x6f; host.bus.mpr[5]=0x70;
                                ram[0]=0x68;
                                /* Re-enter the actual mapper with no saved resume
                                 * flag. The old descriptor pointer is irrelevant
                                 * to the mapper, and may refer to another glyph. */
                                {
                                    uint8_t saved[8192], mpr[8];
                                    TheronV1ColdCpu saved_cpu=host.cpu;
                                    memcpy(saved,ram,sizeof saved);
                                    memcpy(mpr,host.bus.mpr,sizeof mpr);
                                    for(unsigned n=0;host.cpu.pc!=0x44fbu && n<8;n++)
                                        assert(theron_v1_startup_low_jp_renderer_step(
                                            &host.bus,&host.cpu,&cycles) && cycles);
                                    assert(host.cpu.pc==0x44fbu && host.cpu.sp==0xe9u);
                                    ram[1]=0x34; ram[2]=0x12;
                                    host.bus.mpr[4]=0x70;
                                    TheronV1NativeBootBridge *r=calloc(1,sizeof *r);
                                    assert(r);
                                    TheronV1HostLineClock l={0};
                                    TheronV1HostAudioClockBridge a={.line=&l};
                                    r->stage.runtime.host=host;
                                    r->stage.stage2.host=&r->stage.runtime.host;
                                    r->stage.stage2.audio=&a;
                                    r->phase=BOOT_LOADED; r->startup_ready=true;
                                    r->startup_far_source.jp=true;
                                    r->speed=THERON_CPU_CLOCK_HIGH;
                                    ram[0x1ea]^=1;
                                    assert(!theron_v1_startup_low_jp_renderer_step(
                                        &r->stage.runtime.host.bus,&r->stage.runtime.host.cpu,&cycles));
                                    ram[0x1ea]^=1;
                                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(r,1000);
                                    assert(rr==THERON_BOOT_BRIDGE_STEP && r->remaining==9 &&
                                        r->startup_low_jp_resume &&
                                        r->stage.runtime.host.cpu.pc==0x44fcu);
                                    for(unsigned n=0;r->stage.runtime.host.cpu.pc!=0x5e45u && n<16;n++) {
                                        r->remaining=0;
                                        assert(theron_v1_native_boot_bridge_step(r,1000)==
                                            THERON_BOOT_BRIDGE_STEP && r->remaining);
                                    }
                                    assert(r->stage.runtime.host.cpu.pc==0x5e45u &&
                                        r->stage.runtime.host.bus.mpr[5]==0x71u);
                                    free(r);
                                    memcpy(ram,saved,sizeof saved);
                                    memcpy(host.bus.mpr,mpr,sizeof mpr); host.cpu=saved_cpu;
                                }
                                for(unsigned n=0;host.cpu.pc!=0xa47d && n<40;n++)
                                    assert(theron_v1_startup_low_jp_renderer_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0xa47d && host.cpu.sp==0xe6 &&
                                    host.bus.mpr[5]==0x71 && ram[0x1e7]==0x51 &&
                                    ram[0x1e8]==0x5e && ram[0x1ec]==0x70);
                                assert(theron_v1_startup_low_jp_tile_frame(&host.bus));
                                ram[0x1e7]^=1;
                                assert(!theron_v1_startup_low_jp_tile_begin(
                                    &tia,&host.bus,&host.cpu,3));
                                ram[0x1e7]^=1;
                                uint8_t tile[24];
                                memcpy(tile,ram+0x8e,sizeof tile);
                                assert(theron_v1_startup_low_jp_tile_begin(
                                    &tia,&host.bus,&host.cpu,3));
                                TheronV1NativeTiaResult tile_result;
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE &&
                                    host.cpu.pc==0xa484 && host.cpu.sp==0xe6 &&
                                    !memcmp(ram+0xf2c,tile,sizeof tile));
                                /* Exercise the public dispatcher, including
                                 * consecutive mutating tile instructions. */
                                TheronV1NativeBootBridge *tile_probe=calloc(1,sizeof *tile_probe);
                                assert(tile_probe);
                                tile_probe->stage.runtime.host=host;
                                TheronV1SceneColdHost *tile_host=&tile_probe->stage.runtime.host;
                                TheronV1HostLineClock tile_line={0};
                                TheronV1HostAudioClockBridge tile_clock={.line=&tile_line};
                                tile_probe->stage.stage2.host=tile_host;
                                tile_probe->stage.stage2.audio=&tile_clock;
                                tile_probe->phase=BOOT_LOADED;
                                tile_probe->startup_ready=true;
                                tile_probe->startup_far_source.jp=true;
                                tile_probe->startup_low_jp_resume=true;
                                tile_probe->speed=THERON_CPU_CLOCK_HIGH;
                                const uint16_t pcs[]={0xa484,0xa486,0xa488,0xa48a,0xa421};
                                for(unsigned n=0;n<4;n++) {
                                    assert(tile_host->cpu.pc==pcs[n]);
                                    tile_probe->remaining=0;
                                    assert(theron_v1_native_boot_bridge_step(tile_probe,1000)==
                                        THERON_BOOT_BRIDGE_STEP);
                                    assert(tile_host->cpu.pc==pcs[n+1] && tile_probe->remaining==12);
                                }
                                host.cpu=tile_host->cpu;
                                free(tile_probe);
                                assert(host.cpu.pc==0xa421 && ram[0x9d]==3 &&
                                    ram[0x9e]==4);
                                ram[0x1e7]^=1;
                                assert(!theron_v1_startup_low_jp_loop_step(
                                    &host.bus,&host.cpu,&cycles));
                                ram[0x1e7]^=1;
                                for(unsigned n=0;host.cpu.pc!=0x5e52 && n<2000;n++)
                                    assert(theron_v1_startup_low_jp_loop_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0x5e52 && host.cpu.sp==0xe8);
                                ram[0x1eb]^=1;
                                assert(!theron_v1_startup_low_jp_post_step(
                                    &host.bus,&host.cpu,&cycles));
                                ram[0x1eb]^=1;
                                assert(theron_v1_startup_low_jp_post_step(
                                    &host.bus,&host.cpu,&cycles) && cycles==7);
                                assert(host.cpu.pc==0xa48c && host.cpu.sp==0xe6 &&
                                    ram[0x1e7]==0x54 && ram[0x1e8]==0x5e);
                                for(unsigned n=0;host.cpu.pc!=0xa120 &&
                                    host.cpu.pc!=0xa415 && host.cpu.pc!=0x5e55 && n<300;n++)
                                    assert(theron_v1_startup_low_jp_post_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0xa120 || host.cpu.pc==0xa415 ||
                                    host.cpu.pc==0x5e55);
                                if(host.cpu.pc==0xa120u) {
                                    for(unsigned n=0;host.cpu.pc!=0xa135u &&
                                        host.cpu.pc!=0xa415u && n<24;n++)
                                        assert(gr_nested_glyph_step(&host.bus,
                                            &host.cpu,&cycles,true,0xe6u) && cycles);
                                    if(host.cpu.pc==0xa135u) {
                                        assert(gr_nested_glyph_tii(&tia,&host.bus,
                                            &host.cpu,true,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE &&
                                            host.cpu.pc==0xa13cu);
                                        for(unsigned n=0;host.cpu.pc!=0xa144u && n<5;n++)
                                            assert(gr_nested_glyph_tail_step(&host.bus,
                                                &host.cpu,&cycles,true,0xe6u) && cycles);
                                        assert(host.cpu.pc==0xa144u);
                                    } else assert(host.cpu.pc==0xa415u);
                                }
                                if(host.cpu.pc==0xa415u) {
                                    assert(collision_glyph_address_frame(&host.bus,true,0xe3u));
                                    for(unsigned n=0;host.cpu.pc!=0x5de6u && n<160;n++)
                                        assert(theron_v1_collision_glyph_address_step(
                                            &host.bus,&host.cpu,&cycles,true,0xe3u) && cycles);
                                    assert(host.cpu.pc==0x5de6u);
                                } else if(host.cpu.pc==0xa144u) {
                                    for(unsigned n=0;host.cpu.pc!=0xa2b6u &&
                                        host.cpu.pc!=0xa190u && n<64;n++)
                                        assert(gr_jp_nested_dispatch_step(&host.bus,
                                            &host.cpu,&cycles,0xe6u) && cycles);
                                    assert(host.cpu.pc==0xa2b6u || host.cpu.pc==0xa190u);
                                }
                                /* Exercise both source-qualified low wrapper
                                 * frames even when the data-dependent glyph
                                 * selects the other branch. */
                                ram[0x1e4]=0xb8; ram[0x1e5]=0xa4;
                                host.cpu.pc=0xa415; host.cpu.sp=0xe3;
                                assert(collision_glyph_address_frame(&host.bus,true,0xe3u));
                                ram[0x1e4]^=1;
                                assert(!collision_glyph_address_frame(&host.bus,true,0xe3u));
                                ram[0x1e4]^=1;
                                for(unsigned n=0;host.cpu.pc!=0x5de6u && n<160;n++)
                                    assert(theron_v1_collision_glyph_address_step(
                                        &host.bus,&host.cpu,&cycles,true,0xe3u) && cycles);
                                assert(host.cpu.pc==0x5de6u);
                                assert(theron_v1_collision_glyph_mapper_step(
                                    &host.bus,&host.cpu,&cycles,true,0xe3u) && cycles==5);
                                assert(host.cpu.pc==0x5de9u);
                                assert(theron_v1_collision_glyph_mapper_step(
                                    &host.bus,&host.cpu,&cycles,true,0xe3u) && cycles==7);
                                assert(host.cpu.pc==0x45ddu);
                                ram[0x1e0]=0x2e; ram[0x1e1]=0xa1;
                                ram[0x1e4]=0xaa; ram[0x1e5]=0xa4;
                                host.cpu.pc=0xa144; host.cpu.sp=0xe3; host.cpu.x=0;
                                for(unsigned n=0;host.cpu.pc!=0xa2b6u &&
                                    host.cpu.pc!=0xa190u && n<64;n++)
                                    assert(gr_jp_nested_dispatch_step(&host.bus,
                                        &host.cpu,&cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa2b6u || host.cpu.pc==0xa190u);
                                /* Select the BIOS branch using the authentic
                                 * dispatch and its enclosing stack frame. */
                                ram[0xa3]=1; host.cpu.pc=0xa144u; host.cpu.x=0;
                                for(unsigned n=0;host.cpu.pc!=0xa190u && n<64;n++)
                                    assert(gr_jp_nested_dispatch_step(&host.bus,
                                        &host.cpu,&cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa190u && host.cpu.sp==0xe3u);
                                assert(gr_jp_bios_tai_begin(&tia,&host.bus,&host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE &&
                                    host.cpu.pc==0xa197u);
                                assert(gr_jp_bios_call_step(&host.bus,&host.cpu,&cycles,0xe6u)
                                    && cycles==7 && host.cpu.pc==0xe060u);
                                ram[0x1e7]^=1;
                                assert(theron_v1_native_loaded_entry_step(
                                    &host.bus,&host.cpu,&cycles)==THERON_LOADED_ENTRY_INVALID);
                                ram[0x1e7]^=1;
                                for(unsigned n=0;host.cpu.pc!=0xa19au && n<300;n++)
                                    assert(theron_v1_native_loaded_entry_step(
                                        &host.bus,&host.cpu,&cycles)==THERON_LOADED_ENTRY_STEP && cycles);
                                assert(host.cpu.pc==0xa19au && host.cpu.sp==0xe3u);
                                host.bus.mpr[6]^=1;
                                assert(!gr_jp_normalize_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                host.bus.mpr[6]^=1;
                                for(unsigned n=0;host.cpu.pc!=0xa209u && n<10000;n++)
                                    assert(gr_jp_normalize_step(&host.bus,&host.cpu,&cycles,0xe6u)
                                        && cycles);
                                assert(host.cpu.pc==0xa209u && host.cpu.sp==0xe3u);
                                for(unsigned n=0;host.cpu.pc!=0xa357u && n<10000;n++)
                                    assert(gr_jp_glyph_copy_step(&host.bus,&host.cpu,&cycles,0xe6u)
                                        && cycles);
                                assert(host.cpu.pc==0xa357u && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x38 && ram[0x1e3]==0xa2);
                                /* Run the first tile setup and clock each
                                 * interrupt-atomic transfer through its RTS. */
                                unsigned transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa239u && n<2000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa239u && host.cpu.sp==0xe3u &&
                                    transfers>=3);
                                assert(gr_jp_pose_caller_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && cycles==7 &&
                                    host.cpu.pc==0xa3fbu && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x3b && ram[0x1e3]==0xa2);
                                ram[0x1e2]^=1;
                                assert(!gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u));
                                ram[0x1e2]^=1;
                                for(unsigned n=0;host.cpu.pc!=0xa23cu && n<24;n++)
                                    assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa23cu && host.cpu.sp==0xe3u);
                                for(unsigned n=0;host.cpu.pc!=0xa357u && n<3;n++)
                                    assert(gr_jp_pose_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa357u && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x41 && ram[0x1e3]==0xa2);
                                transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa242u && n<2000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa242u && host.cpu.sp==0xe3u &&
                                    transfers>=3);
                                /* Both paths use the actual $9D branch.
                                 * A nonzero value calls a third tile. */
                                TheronV1ColdCpu second_return=host.cpu;
                                ram[0x9d]=0;
                                for(unsigned n=0;host.cpu.pc!=0xa253u && n<2;n++)
                                    assert(gr_jp_pose_next_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa253u && host.cpu.sp==0xe3u);
                                host.cpu=second_return; ram[0x9d]=1;
                                for(unsigned n=0;host.cpu.pc!=0xa3fbu && n<4;n++)
                                    assert(gr_jp_pose_next_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa3fbu && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x48 && ram[0x1e3]==0xa2);
                                for(unsigned n=0;host.cpu.pc!=0xa249u && n<24;n++)
                                    assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa249u && host.cpu.sp==0xe3u);
                                for(unsigned n=0;host.cpu.pc!=0xa357u && n<4;n++)
                                    assert(gr_jp_pose_next_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa357u && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x52 && ram[0x1e3]==0xa2);
                                transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa253u && n<2000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa253u && host.cpu.sp==0xe3u &&
                                    transfers>=3);
                                assert(gr_jp_pose_address_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && cycles==8 &&
                                    host.cpu.pc==0xa2aeu && host.cpu.sp==0xe1u &&
                                    ram[0x1e2]==0x54 && ram[0x1e3]==0xa2);
                                assert(!gr_jp_pose_tail_transfer(&tia,&host.bus,
                                    &host.cpu,0xe6u,3));
                                assert(gr_jp_pose_address_transfer(&tia,&host.bus,
                                    &host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE &&
                                    host.cpu.pc==0xa2b5u);
                                assert(gr_jp_pose_address_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && cycles==7 &&
                                    host.cpu.pc==0xa255u && host.cpu.sp==0xe3u);
                                assert(gr_jp_pose_address_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && cycles==7 &&
                                    host.cpu.pc==0xa407u && host.cpu.sp==0xe1u);
                                for(unsigned n=0;host.cpu.pc!=0xa258u && n<24;n++)
                                    assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa258u && host.cpu.sp==0xe3u);
                                transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa26bu && n<5000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else if(host.cpu.pc>=0xa33eu && host.cpu.pc<=0xa356u) {
                                        assert(gr_jp_third_tile_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa3fbu && host.cpu.pc<=0xa414u) {
                                        assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa258u && host.cpu.pc<=0xa268u) {
                                        assert(gr_jp_pose_tiles_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa26bu && host.cpu.sp==0xe3u &&
                                    transfers>=6);
                                TheronV1ColdCpu third_return=host.cpu;
                                ram[0x9d]=0;
                                for(unsigned n=0;host.cpu.pc!=0xa27cu && n<2;n++)
                                    assert(gr_jp_pose_fourth_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa27cu && host.cpu.sp==0xe3u);
                                host.cpu=third_return; ram[0x9d]=1;
                                transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa27cu && n<3000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else if(host.cpu.pc>=0xa33eu && host.cpu.pc<=0xa356u) {
                                        assert(gr_jp_third_tile_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa3fbu && host.cpu.pc<=0xa414u) {
                                        assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa26bu && host.cpu.pc<=0xa279u) {
                                        assert(gr_jp_pose_fourth_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa27cu && host.cpu.sp==0xe3u &&
                                    transfers>=3);
                                /* Exercise the direct tail return and the
                                 * local BSR/JSR path using the same frame. */
                                TheronV1ColdCpu fourth_return=host.cpu;
                                ram[0x9e]=0;
                                for(unsigned n=0;host.cpu.pc!=0xa2aeu && n<2;n++)
                                    assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa2aeu && host.cpu.sp==0xe3u);
                                assert(gr_jp_pose_tail_transfer(&tia,&host.bus,
                                    &host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE &&
                                    host.cpu.pc==0xa2b5u);
                                assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && host.cpu.pc==0xa4abu &&
                                    host.cpu.sp==0xe5u);
                                host.cpu=fourth_return; ram[0x9e]=1;
                                for(unsigned n=0;host.cpu.pc!=0xa2aeu && n<5;n++)
                                    assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa2aeu && host.cpu.sp==0xe1u &&
                                    ram[0xa2]==0);
                                assert(!gr_jp_pose_address_transfer(&tia,&host.bus,
                                    &host.cpu,0xe6u,3));
                                assert(gr_jp_pose_tail_transfer(&tia,&host.bus,
                                    &host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE);
                                assert(!gr_jp_pose_address_step(&host.bus,
                                    &host.cpu,&cycles,0xe6u));
                                for(unsigned n=0;host.cpu.pc!=0xa407u && n<3;n++)
                                    assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa407u && host.cpu.sp==0xe1u);
                                for(unsigned n=0;host.cpu.pc!=0xa287u && n<24;n++)
                                    assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa287u && host.cpu.sp==0xe3u);
                                assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,
                                    &cycles,0xe6u) && cycles==7 &&
                                    host.cpu.pc==0xa407u);
                                for(unsigned n=0;host.cpu.pc!=0xa28au && n<24;n++)
                                    assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa28au && host.cpu.sp==0xe3u);
                                transfers=0;
                                for(unsigned n=0;host.cpu.pc!=0xa29du && n<5000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                        ++transfers;
                                    } else if(host.cpu.pc>=0xa33eu && host.cpu.pc<=0xa356u) {
                                        assert(gr_jp_third_tile_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa3fbu && host.cpu.pc<=0xa414u) {
                                        assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa28au && host.cpu.pc<=0xa29au) {
                                        assert(gr_jp_pose_rest_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa29du && host.cpu.sp==0xe3u &&
                                    transfers>=6);
                                uint8_t last_ram[8192],last_mpr[8]; memcpy(last_ram,ram,sizeof last_ram); memcpy(last_mpr,host.bus.mpr,8);
                                TheronV1ColdCpu rest_return=host.cpu;
                                ram[0x9d]=0;
                                assert(gr_jp_pose_last_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                assert(gr_jp_pose_last_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                assert(host.cpu.pc==0xa2aeu);
                                assert(gr_jp_pose_tail_transfer(&tia,&host.bus,&host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE);
                                assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                assert(host.cpu.pc==0xa4abu && host.cpu.sp==0xe5u);
                                /* The glyph mapper may leave MPR4 mapped while
                                 * the enclosing frame retains its original bank. */
                                uint8_t prior_bank=ram[0],prior_saved=ram[0x1eb];
                                ram[0]=0x68; ram[0x1eb]=0x70;
                                host.bus.mpr[4]=0x74;
                                assert(gr_jp_post_glyph_frame(&host.bus,0xe6u));
                                host.bus.mpr[4]=0x75;
                                assert(!gr_jp_post_glyph_frame(&host.bus,0xe6u));
                                host.bus.mpr[4]=0x74;
                                ram[0x1ec]^=1;
                                assert(!gr_jp_post_glyph_frame(&host.bus,0xe6u));
                                ram[0x1ec]^=1;
                                /* Exercise the public bridge through the selected
                                 * $A4D2 JSR, whose $A3FB helper shares a PC
                                 * with the separate tile caller. */
                                {
                                    uint8_t saved_ram[8192];
                                    memcpy(saved_ram,ram,sizeof saved_ram);
                                    TheronV1NativeBootBridge *route=calloc(1,sizeof *route);
                                    assert(route);
                                    TheronV1HostLineClock route_line={0};
                                    TheronV1HostAudioClockBridge route_clock={.line=&route_line};
                                    route->stage.runtime.host=host;
                                    TheronV1SceneColdHost *rh=&route->stage.runtime.host;
                                    route->stage.stage2.host=rh;
                                    route->stage.stage2.audio=&route_clock;
                                    route->phase=BOOT_LOADED; route->startup_ready=true;
                                    route->startup_far_source.jp=true;
                                    route->startup_low_jp_resume=true;
                                    route->speed=THERON_CPU_CLOCK_HIGH;
                                    ram[0x9d]=8; ram[0xa4]=0; ram[0x873]=0;
                                    for(unsigned n=0;rh->cpu.pc!=0xa3fbu && n<32;n++) {
                                        route->remaining=0;
                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                    }
                                    assert(rh->cpu.pc==0xa3fbu && rh->cpu.sp==0xe0u);
                                    for(unsigned n=0;rh->cpu.pc!=0xa4d5u && n<16;n++) {
                                        route->remaining=0;
                                        assert(theron_v1_native_boot_bridge_step(route,1000)==
                                            THERON_BOOT_BRIDGE_STEP && route->remaining);
                                    }
                                    assert(rh->cpu.pc==0xa4d5u && rh->cpu.sp==0xe2u);
                                    free(route); memcpy(ram,saved_ram,sizeof saved_ram);
                                }
                                TheronV1ColdCpu saved_cpu=host.cpu;
                                uint8_t stack_pair[]={ram[0x1e4],ram[0x1e5]};
                                assert(gr_jp_post_glyph_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                assert(host.cpu.pc==0xa4bbu && host.cpu.sp==0xe3u &&
                                       host.bus.mpr[4]==0x74);
                                host.cpu=saved_cpu;
                                ram[0x1e4]=stack_pair[0]; ram[0x1e5]=stack_pair[1];
                                host.bus.mpr[4]=last_mpr[4];
                                ram[0]=prior_bank; ram[0x1eb]=prior_saved;
                                for(unsigned n=0;host.cpu.pc!=0xa496u && n<64;n++)
                                    assert(gr_jp_post_glyph_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa496u && host.cpu.sp==0xe6u);
                                /* Exercise the terminator and actual wrapper RTS. */
                                ram[0x99]=0x80; ram[0x9a]=0x20; ram[0x80]=0;
                                for(unsigned n=0;host.cpu.pc!=0x5e55u && n<8;n++)
                                    assert(gr_jp_post_glyph_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0x5e55u && host.cpu.sp==0xe8u);
                                for(unsigned n=0;host.cpu.pc!=0x5e5eu && n<8;n++)
                                    assert(gr_low_jp_return_step(&host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0x5e5eu && host.cpu.sp==0xeau);
                                assert(gr_low_jp_return_tii(&tia,&host.bus,&host.cpu,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE);
                                for(unsigned n=0;host.cpu.pc!=0xdaa7u && n<32;n++)
                                    assert(gr_low_jp_return_step(&host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0xdaa7u && host.cpu.sp==0xeeu &&
                                    host.bus.mpr[5]==0x70u);
                                uint8_t next_x,next_y;
                                assert(theron_v1_scene_cold_bus_read(&host.bus,0xdaaa,&next_x));
                                assert(theron_v1_scene_cold_bus_read(&host.bus,0xdaab,&next_y));
                                for(unsigned n=0;host.cpu.pc!=0x5e3du && n<32;n++)
                                    assert(theron_v1_startup_low_jp_glyph_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0x5e3du && host.cpu.sp==0xecu &&
                                    host.cpu.x==next_x && host.cpu.y==next_y);
                                for(unsigned n=0;host.cpu.pc!=0xa47du && n<24;n++) {
                                    if(host.cpu.pc==0x5e52u)
                                        assert(theron_v1_startup_low_jp_post_step(
                                            &host.bus,&host.cpu,&cycles) && cycles);
                                    else
                                        assert(theron_v1_startup_low_jp_renderer_step(
                                            &host.bus,&host.cpu,&cycles) && cycles);
                                }
                                assert(host.cpu.pc==0xa47du && host.cpu.sp==0xe6u &&
                                    host.bus.mpr[5]==0x71u);
                                assert(theron_v1_startup_low_jp_tile_begin(
                                    &tia,&host.bus,&host.cpu,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE);
                                for(unsigned n=0;host.cpu.pc!=0xa421u && n<8;n++)
                                    assert(theron_v1_startup_low_jp_tile_step(
                                        &host.bus,&host.cpu,&cycles) && cycles);
                                assert(host.cpu.pc==0xa421u);
                                for(unsigned n=0;host.cpu.pc!=0x5e55u && host.cpu.pc!=0xa4a8u &&
                                    host.cpu.pc!=0xa4b6u && n<10000;n++) {
                                    uint16_t pc=host.cpu.pc; bool ok;
                                    if(pc==0xa47du) {
                                        assert(theron_v1_startup_low_jp_tile_begin(
                                            &tia,&host.bus,&host.cpu,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE); continue;
                                    } else if(pc==0x5e52u || (pc>=0xa48cu && pc<0xa496u))
                                        ok=theron_v1_startup_low_jp_post_step(&host.bus,&host.cpu,&cycles);
                                    else if(pc>=0xa484u && pc<=0xa48au)
                                        ok=theron_v1_startup_low_jp_tile_step(&host.bus,&host.cpu,&cycles);
                                    else if(pc>=0xa421u && pc<=0xa47cu)
                                        ok=theron_v1_startup_low_jp_loop_step(&host.bus,&host.cpu,&cycles);
                                    else if(pc>=0xa3fbu && pc<=0xa406u && host.cpu.sp==0xe4u)
                                        ok=theron_v1_startup_low_jp_loop_step(&host.bus,&host.cpu,&cycles);
                                    else
                                        ok=gr_jp_post_glyph_step(&host.bus,&host.cpu,&cycles,0xe6u);
                                    assert(ok && cycles);
                                }
                                assert(host.cpu.pc==0x5e55u);
                                {
                                    for(unsigned n=0;host.cpu.pc!=0x5e5eu && n<8;n++)
                                        assert(gr_low_jp_return_step(&host.bus,&host.cpu,&cycles) && cycles);
                                    assert(gr_low_jp_return_tii(&tia,&host.bus,&host.cpu,3));
                                    do { tile_result=theron_v1_native_loaded_tia_step(
                                        &tia,&host.bus,&host.cpu,&clock,1000); }
                                    while(tile_result==THERON_NATIVE_TIA_STEP);
                                    assert(tile_result==THERON_NATIVE_TIA_DONE);
                                    for(unsigned n=0;host.cpu.pc!=0xdadeu && n<40;n++)
                                        assert(gr_low_jp_return_step(&host.bus,&host.cpu,&cycles) && cycles);
                                    assert(host.cpu.pc==0xdadeu && host.cpu.sp==0xeeu);
                                    TheronV1ColdCpu after_loop=host.cpu;
                                    for(unsigned enabled=0;enabled<2;enabled++) {
                                        host.cpu=after_loop; ram[0xb9]=enabled?2:0;
                                        for(unsigned n=0;n<3;n++)
                                            assert(theron_v1_startup_da7b_step(
                                                &host.bus,&host.cpu,&cycles) && cycles);
                                        assert(host.cpu.pc==(enabled?0xdae4u:0xdb31u));
                                    }
                                    for(unsigned path=0;path<5;path++) {
                                        host.cpu=after_loop;
                                        ram[0xb9]=path<2?0x20:path==4?4:0;
                                        ram[0xba]=path==1 || path==2 ? 1:0;
                                        ram[0xbb]=0;
                                        for(unsigned n=0;host.cpu.pc!=0xdb31u && n<4;n++)
                                            assert(theron_v1_startup_da7b_step(
                                                &host.bus,&host.cpu,&cycles) && cycles);
                                        assert(host.cpu.pc==0xdb31u);
                                        for(unsigned n=0;n<24 && host.cpu.pc!=0xdb42u &&
                                            host.cpu.pc!=0xdb5bu && host.cpu.pc!=0xdb76u &&
                                            host.cpu.pc!=0xdb85u;n++)
                                            assert(gr_low_jp_dispatch_step(
                                                &host.bus,&host.cpu,&cycles) && cycles);
                                        assert(host.cpu.pc==(path<2?0xdb42u:path==2?0xdb5bu:
                                            path==3?0xdb85u:0xdb76u));
                                        if(path==0 || path==3 || path==4) {
                                            TheronV1ColdCpu saved=host.cpu;
                                            uint8_t saved_ram[8192];
                                            memcpy(saved_ram,ram,sizeof saved_ram);
                                            if(path==0) {
                                                assert(host.cpu.sp==0xedu);
                                                assert(gr_jsr(&host.bus,&host.cpu,0xd69cu));
                                                assert(host.cpu.pc==0xd69cu && host.cpu.sp==0xebu);
                                                assert(ram[0x1ec]==0x44 && ram[0x1ed]==0xdb);
                                            } else {
                                                for(unsigned n=0;n<40 && host.cpu.pc!=0xdb80u &&
                                                    host.cpu.pc!=0xdb94u && host.cpu.pc!=0xdba3u &&
                                                    host.cpu.pc!=0xdbaau && host.cpu.pc!=0xdbb3u;n++)
                                                    assert(gr_low_jp_command_step(
                                                        &host.bus,&host.cpu,&cycles) && cycles);
                                                assert(host.cpu.pc==(path==4?0xdb80u:0xdbb3u));
                                                assert(host.cpu.sp==0xeeu);
                                            }
                                            host.cpu=saved; memcpy(ram,saved_ram,sizeof saved_ram);
                                        }
                                        if(path<2) assert(host.cpu.sp==0xedu &&
                                            host.cpu.a==(path?5u:1u));
                                        if(path==2) {
                                            TheronV1ColdCpu local=host.cpu;
                                            for(unsigned match=0;match<2;match++) {
                                                host.cpu=local; ram[0xdb]=match?1:0;
                                                for(unsigned n=0;n<16 && host.cpu.pc!=0xdb5eu &&
                                                    host.cpu.pc!=0xd695u;n++)
                                                    assert(gr_low_jp_local_step(
                                                        &host.bus,&host.cpu,&cycles) && cycles);
                                                assert(host.cpu.pc==(match?0xd695u:0xdb5eu));
                                                assert(host.cpu.sp==(match?0xebu:0xeeu));
                                                if(match) {
                                                    /* Execute the real $D695 far gateway
                                                     * under the low-bitmap caller frame. */
                                                    TheronV1ColdCpu saved_cpu=host.cpu;
                                                    uint8_t saved_ram[8192],saved_mpr[8],saved_cd[8192];
                                                    memcpy(saved_ram,ram,8192);
                                                    memcpy(saved_mpr,host.bus.mpr,8);
                                                    memcpy(saved_cd,cd,8192);
                                                    host.bus.mpr[5]=0x70;
                                                    host.bus.mpr[6]=0x6a;
                                                    StartupBus ctx={&host.bus,false};
                                                    TheronV1HostCpuIrqBus io={.context=&ctx,
                                                        .read=startup_read,.peek=startup_read,
                                                        .write=startup_write};
                                                    TheronV1SystemIrq1Cpu cpu={0};
                                                    cpu=startup_cpu(host.cpu);
                                                    TheronV1StartupFarEntry far={0};
                                                    ram[0x1ed]^=1;
                                                    assert(theron_v1_startup_far_entry_step(
                                                        &b.startup_far_source,&far,&cpu,
                                                        host.bus.mpr,&io)==THERON_START_FAR_INVALID);
                                                    ram[0x1ed]^=1;
                                                    unsigned n=0;
                                                    TheronV1StartupFarResult fr;
                                                    do {
                                                        fr=theron_v1_startup_far_entry_step(
                                                            &b.startup_far_source,&far,&cpu,
                                                            host.bus.mpr,&io);
                                                        assert(fr!=THERON_START_FAR_INVALID &&
                                                            ++n<100u);
                                                    } while(fr==THERON_START_FAR_STEP);
                                                    assert(cpu.core.pc==0xd2edu &&
                                                        cpu.core.sp==0xe6u && host.bus.mpr[6]==0x6cu);
                                                    assert(ram[0x1e7]==0x21 && ram[0x1e8]==0x46 &&
                                                        ram[0x1e9]==0x6a && ram[0x1ea]==0x99 &&
                                                        ram[0x1eb]==0xd6 && ram[0x1ed]==0x5d &&
                                                        ram[0x1ee]==0xdb);
                                                    assert(theron_v1_startup_object_low_jp_frame(&host.bus));
                                                    ram[0x1ee]^=1;
                                                    assert(!theron_v1_startup_object_low_jp_frame(&host.bus));
                                                    ram[0x1ee]^=1;
                                                    unsigned object_cycles=0;
                                                    assert(theron_v1_startup_object_step(&host.bus,
                                                        &host.cpu,&object_cycles,true)==
                                                        THERON_START_OBJECT_INVALID);
                                                    host.cpu= (TheronV1ColdCpu){cpu.core.pc,
                                                        cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
                                                    assert(theron_v1_startup_object_step(&host.bus,
                                                        &host.cpu,&object_cycles,true)==
                                                        THERON_START_OBJECT_CALL);
                                                    assert(host.cpu.pc==0x453a &&
                                                        host.cpu.sp==0xe4 && object_cycles==7);
                                                    assert(theron_v1_native_game_command_helper_step(
                                                        &host.bus,&host.cpu,true,&object_cycles));
                                                    assert(object_cycles>0);
                                                    unsigned steps=0;
                                                    while(host.cpu.pc!=0xd2f1u) {
                                                        assert(++steps<100u);
                                                        assert(theron_v1_native_game_command_helper_step(
                                                            &host.bus,&host.cpu,true,&object_cycles));
                                                    }
                                                    assert(host.cpu.sp==0xe4u);
                                                    assert(theron_v1_startup_object_step(&host.bus,
                                                        &host.cpu,&object_cycles,true)==
                                                        THERON_START_OBJECT_STEP && object_cycles==29u);
                                                    assert(host.cpu.pc==0xd2f8u);
                                                    for(steps=0;host.cpu.pc!=0xd304u && steps<8u;steps++)
                                                        assert(theron_v1_startup_object_step(&host.bus,
                                                            &host.cpu,&object_cycles,true)==
                                                            THERON_START_OBJECT_STEP && object_cycles);
                                                    assert(host.cpu.pc==0xd304u &&
                                                        host.cpu.sp==0xe3u);
                                                    cpu=startup_cpu(host.cpu);
                                                    far=(TheronV1StartupFarEntry){0};
                                                    ram[0x1ed]^=1;
                                                    assert(theron_v1_startup_far_entry_step(
                                                        &b.startup_far_source,&far,&cpu,
                                                        host.bus.mpr,&io)==THERON_START_FAR_INVALID);
                                                    ram[0x1ed]^=1;
                                                    n=0;
                                                    do {
                                                        fr=theron_v1_startup_far_entry_step(
                                                            &b.startup_far_source,&far,&cpu,
                                                            host.bus.mpr,&io);
                                                        assert(fr!=THERON_START_FAR_INVALID &&
                                                            ++n<100u);
                                                    } while(fr==THERON_START_FAR_STEP);
                                                    assert(cpu.core.pc==0xd73bu &&
                                                        cpu.core.sp==0xdeu && host.bus.mpr[6]==0x6eu);
                                                    assert(ram[0x1df]==0x21 && ram[0x1e0]==0x46 &&
                                                        ram[0x1e1]==0x6c && ram[0x1e2]==0x08 &&
                                                        ram[0x1e3]==0xd3 && ram[0x1e5]==0x77 &&
                                                        ram[0x1e6]==0x45);
                                                    host.cpu=(TheronV1ColdCpu){cpu.core.pc,
                                                        cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
                                                    steps=0;
                                                    while(host.cpu.pc!=0xd75eu && steps++<100u) {
                                                        assert(theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles)==
                                                            THERON_LOADED_ENTRY_STEP);
                                                        assert(object_cycles);
                                                    }
                                                    assert(steps<100u && host.cpu.sp==0xdbu);
                                                    /* The $D75E far call retains Y above the
                                                     * low-JP direction frame. Exercise the
                                                     * actual gateway and the lookup prefix. */
                                                    cpu=startup_cpu(host.cpu);
                                                    far=(TheronV1StartupFarEntry){0};
                                                    n=0;
                                                    do {
                                                        fr=theron_v1_startup_far_entry_step(
                                                            &b.startup_far_source,&far,&cpu,
                                                            host.bus.mpr,&io);
                                                        assert(fr!=THERON_START_FAR_INVALID &&
                                                            ++n<100u);
                                                    } while(fr==THERON_START_FAR_STEP);
                                                    assert(cpu.core.pc==0xd2b7u &&
                                                        cpu.core.sp==0xd6u && host.bus.mpr[6]==0x6au);
                                                    host.cpu=(TheronV1ColdCpu){cpu.core.pc,
                                                        cpu.a,cpu.x,cpu.y,cpu.core.p,cpu.core.sp};
                                                    ram[0x1db]^=1;
                                                    assert(theron_v1_native_loaded_entry_step(
                                                        &host.bus,&host.cpu,&object_cycles)==
                                                        THERON_LOADED_ENTRY_INVALID);
                                                    ram[0x1db]^=1;
                                                    for(steps=0;host.cpu.pc!=0x59b9u &&
                                                        host.cpu.pc!=0x4622u && host.cpu.pc!=0x5abdu &&
                                                        steps<100u;steps++)
                                                    {
                                                        TheronV1LoadedEntryResult lr=theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles);
                                                        assert(lr==THERON_LOADED_ENTRY_STEP && object_cycles);
                                                    }
                                                    assert(steps<100u);
                                                    assert(host.cpu.pc==0x59b9u ||
                                                        host.cpu.pc==0x4622u || host.cpu.pc==0x5abdu);
                                                    for(steps=0;host.cpu.pc>=0x59b9u &&
                                                        host.cpu.pc<=0x5a44u && steps<500u;steps++)
                                                        assert(theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles)==
                                                            THERON_LOADED_ENTRY_STEP && object_cycles);
                                                    assert(steps<500u);
                                                    assert(host.cpu.pc==0x4622u &&
                                                        host.cpu.sp==0xd8u);
                                                    TheronV1SceneColdHost *saved_host=b.stage.stage2.host;
                                                    b.stage.stage2.host=&host;
                                                    b.startup_ready=true;
                                                    b.startup_object_lookup_far=true;
                                                    b.startup_object_deep_far=true;
                                                    b.startup_low_us_restore=false;
                                                    b.startup_low_jp_deep=false;
                                                    b.startup_low_jp_restore=false;
                                                    b.startup_ground_outer_restore=false;
                                                    b.startup_ground_selected_glyph_far=false;
                                                    b.startup_phase=START_RESTORE;
                                                    TheronV1BootBridgeResult rr;
                                                    for(steps=0;b.startup_phase==START_RESTORE &&
                                                        steps<12u;steps++) {
                                                        b.remaining=0;
                                                        assert(step_startup_scene(&b,&rr) &&
                                                            rr==THERON_BOOT_BRIDGE_STEP);
                                                    }
                                                    b.stage.stage2.host=saved_host;
                                                    assert(host.cpu.pc==0xd763u &&
                                                        host.cpu.sp==0xdbu && host.bus.mpr[6]==0x6eu &&
                                                        !b.startup_object_lookup_far);
                                                    /* Resume the original $D763 caller
                                                     * after the actual lookup and far return. */
                                                    ram[0x1e2]^=1;
                                                    assert(theron_v1_native_loaded_entry_step(
                                                        &host.bus,&host.cpu,&object_cycles)==
                                                        THERON_LOADED_ENTRY_INVALID);
                                                    ram[0x1e2]^=1;
                                                    uint8_t ba=ram[0xba],bb=ram[0xbb];
                                                    assert(theron_v1_native_loaded_entry_step(
                                                        &host.bus,&host.cpu,&object_cycles)==
                                                        THERON_LOADED_ENTRY_STEP && object_cycles==29u);
                                                    assert(host.cpu.pc==0xd76au &&
                                                        ram[0x8c]==ba && ram[0x8d]==bb);
                                                    for(steps=0;host.cpu.pc!=0x5b62u && steps<40u;steps++)
                                                        assert(theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles)==
                                                            THERON_LOADED_ENTRY_STEP && object_cycles);
                                                    assert(steps<40u && host.cpu.pc==0x5b62u &&
                                                        host.cpu.sp==0xd9u && ram[0x1da]==0x9b &&
                                                        ram[0x1db]==0xd7);
                                                    /* Execute the index helper using
                                                     * the actual caller's saved X and
                                                     * the live table in main RAM. */
                                                    ram[0x1da]^=1;
                                                    assert(theron_v1_native_loaded_entry_step(
                                                        &host.bus,&host.cpu,&object_cycles)==
                                                        THERON_LOADED_ENTRY_INVALID);
                                                    ram[0x1da]^=1;
                                                    for(steps=0;host.cpu.pc!=0x5be4u &&
                                                        host.cpu.pc!=0xd79cu && steps<50u;steps++)
                                                        assert(theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles)==
                                                            THERON_LOADED_ENTRY_STEP && object_cycles);
                                                    assert(steps<50u && (host.cpu.pc==0x5be4u ||
                                                        host.cpu.pc==0xd79cu));
                                                    if(host.cpu.pc==0x5be4u)
                                                        assert(host.cpu.sp==0xd6u &&
                                                            ram[0x1d7]==0x7e && ram[0x1d8]==0x5b);
                                                    else
                                                        assert(host.cpu.sp==0xdbu &&
                                                            host.cpu.a==0xffu);
                                                    if(host.cpu.pc==0x5be4u) {
                                                        ram[0x1da]^=1;
                                                        assert(theron_v1_native_loaded_entry_step(
                                                            &host.bus,&host.cpu,&object_cycles)==
                                                            THERON_LOADED_ENTRY_INVALID);
                                                        ram[0x1da]^=1;
                                                        for(steps=0;host.cpu.pc!=0x53efu &&
                                                            host.cpu.pc!=0x5b7fu &&
                                                            host.cpu.pc!=0x5becu &&
                                                            steps<30u;steps++)
                                                            assert(theron_v1_native_loaded_entry_step(
                                                                &host.bus,&host.cpu,&object_cycles)==
                                                                THERON_LOADED_ENTRY_STEP && object_cycles);
                                                        assert(steps<30u);
                                                        if(host.cpu.pc==0x53efu) {
                                                            diff53_check(&host.bus,host.cpu);
                                                            assert(host.cpu.sp==0xd2u &&
                                                                ram[0x1d3]==0xd4 && ram[0x1d4]==0x5b);
                                                            ram[0x1d3]^=1;
                                                            assert(theron_v1_native_loaded_entry_step(
                                                                &host.bus,&host.cpu,&object_cycles)==
                                                                THERON_LOADED_ENTRY_INVALID);
                                                            ram[0x1d3]^=1;
                                                            for(steps=0;host.cpu.pc!=0x5bd5u &&
                                                                host.cpu.pc!=0x5259u &&
                                                                host.cpu.pc!=0x5262u &&
                                                                host.cpu.pc!=0x526au && steps<30u;steps++)
                                                                assert(theron_v1_native_loaded_entry_step(
                                                                    &host.bus,&host.cpu,&object_cycles)==
                                                                    THERON_LOADED_ENTRY_STEP && object_cycles);
                                                            assert(steps<30u);
                                                            if(host.cpu.pc==0x5bd5u) {
                                                                assert(host.cpu.sp==0xd4u);
                                                                for(steps=0;host.cpu.pc!=0x5b7fu &&
                                                                    host.cpu.pc!=0x5434u &&
                                                                    host.cpu.pc!=0x53efu &&
                                                                    steps<20u;steps++)
                                                                    assert(theron_v1_native_loaded_entry_step(
                                                                        &host.bus,&host.cpu,&object_cycles)==
                                                                        THERON_LOADED_ENTRY_STEP && object_cycles);
                                                                assert(steps<20u);
                                                                if(host.cpu.pc==0x5b7fu) {
                                                                    uint8_t saved_a=host.cpu.a;
                                                                    for(steps=0;host.cpu.pc!=0x5434u &&
                                                                        host.cpu.pc!=0x5259u &&
                                                                        host.cpu.pc!=0x5262u &&
                                                                        host.cpu.pc!=0x526au &&
                                                                        steps<40u;steps++)
                                                                        assert(theron_v1_native_loaded_entry_step(
                                                                            &host.bus,&host.cpu,&object_cycles)==
                                                                            THERON_LOADED_ENTRY_STEP && object_cycles);
                                                                    assert(steps<40u);
                                                                    if(host.cpu.pc==0x5434u) {
                                                                        assert(host.cpu.sp==0xd5u &&
                                                                            ram[0x1d6]==0x85 &&
                                                                            ram[0x1d7]==0x5b &&
                                                                            ram[0x1d8]==saved_a);
                                                                        uint8_t table=0;
                                                                        for(steps=0;host.cpu.pc!=0x5b86u &&
                                                                            steps<60u;steps++) {
                                                                            if(host.cpu.pc==0x543au) {
                                                                                assert(host.bus.mpr[3]==0x75u);
                                                                                assert(theron_v1_scene_cold_bus_read(
                                                                                    &host.bus,(uint16_t)(0x7abcu+host.cpu.x),&table));
                                                                            }
                                                                            assert(theron_v1_native_loaded_entry_step(
                                                                                &host.bus,&host.cpu,&object_cycles)==
                                                                                THERON_LOADED_ENTRY_STEP && object_cycles);
                                                                        }
                                                                        assert(steps<60u && host.cpu.sp==0xd7u);
                                                                        assert((uint16_t)(ram[0x14]|((uint16_t)ram[0x15]<<8))==
                                                                            (uint16_t)(0x7b70u+5u*table));
                                                                        for(steps=0;host.cpu.pc!=0xd79cu &&
                                                                            steps<10u;steps++)
                                                                            assert(theron_v1_native_loaded_entry_step(
                                                                                &host.bus,&host.cpu,&object_cycles)==
                                                                                THERON_LOADED_ENTRY_STEP && object_cycles);
                                                                        assert(steps<10u && host.cpu.sp==0xdbu &&
                                                                            host.cpu.a==saved_a);
                                                                    }
                                                                }
                                                            }
                                                        } else
                                                            assert(host.cpu.pc==0x5b7fu &&
                                                                host.cpu.sp==0xd8u && host.cpu.a==0xffu);
                                                    }
                                                    host.cpu=saved_cpu;
                                                    memcpy(ram,saved_ram,8192);
                                                    memcpy(host.bus.mpr,saved_mpr,8);
                                                    memcpy(cd,saved_cd,8192);
                                                }
                                                if(!match) {
                                                    for(unsigned n=0;n<12 && host.cpu.pc!=0xdb85u;n++)
                                                        assert(gr_low_jp_dispatch_step(
                                                            &host.bus,&host.cpu,&cycles) && cycles);
                                                    assert(host.cpu.pc==0xdb85u &&
                                                        (ram[0xb9]&0x40u));
                                                }
                                            }
                                        }
                                    }
                                }
                                host.cpu=rest_return; memcpy(ram,last_ram,sizeof last_ram); memcpy(host.bus.mpr,last_mpr,8); ram[0x9d]=1;
                                for(unsigned n=0;host.cpu.pc!=0xa2aeu && n<5000;n++) {
                                    if(host.cpu.pc==0xa37du || host.cpu.pc==0xa386u ||
                                       host.cpu.pc==0xa3e9u || host.cpu.pc==0xa3f2u) {
                                        assert(gr_jp_tile_vdc_transfer(
                                            &tia,&host.bus,&host.cpu,0xe6u,3));
                                        do { tile_result=theron_v1_native_loaded_tia_step(
                                            &tia,&host.bus,&host.cpu,&clock,1000); }
                                        while(tile_result==THERON_NATIVE_TIA_STEP);
                                        assert(tile_result==THERON_NATIVE_TIA_DONE);
                                    } else if(host.cpu.pc>=0xa33eu && host.cpu.pc<=0xa356u) {
                                        assert(gr_jp_third_tile_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa3fbu && host.cpu.pc<=0xa414u) {
                                        assert(gr_jp_tile_caller_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else if(host.cpu.pc>=0xa29du && host.cpu.pc<=0xa2abu) {
                                        assert(gr_jp_pose_last_step(&host.bus,&host.cpu,
                                            &cycles,0xe6u) && cycles);
                                    } else {
                                        assert((gr_jp_compact_tile_setup_step(
                                            &host.bus,&host.cpu,&cycles,0xe6u) ||
                                            gr_jp_tile_vdc_step(&host.bus,&host.cpu,
                                                &cycles,0xe6u)) && cycles);
                                    }
                                }
                                assert(host.cpu.pc==0xa2aeu && host.cpu.sp==0xe3u);
                                assert(gr_jp_pose_tail_transfer(&tia,&host.bus,&host.cpu,0xe6u,3));
                                do { tile_result=theron_v1_native_loaded_tia_step(
                                    &tia,&host.bus,&host.cpu,&clock,1000); }
                                while(tile_result==THERON_NATIVE_TIA_STEP);
                                assert(tile_result==THERON_NATIVE_TIA_DONE);
                                assert(gr_jp_pose_tail_step(&host.bus,&host.cpu,&cycles,0xe6u));
                                assert(host.cpu.pc==0xa4abu && host.cpu.sp==0xe5u);
                                for(unsigned n=0;host.cpu.pc!=0xa496u && n<64;n++)
                                    assert(gr_jp_post_glyph_step(&host.bus,&host.cpu,
                                        &cycles,0xe6u) && cycles);
                                assert(host.cpu.pc==0xa496u && host.cpu.sp==0xe6u);
                                memcpy(host.bus.mpr,glyph_mpr,sizeof glyph_mpr);
                                host.cpu.pc=0x5e3d; host.cpu.sp=0xec;
                                ram[4]^=1;
                                assert(!theron_v1_startup_low_jp_renderer_step(
                                    &host.bus,&host.cpu,&cycles));
                                ram[4]^=1;
                                host.cpu.pc=0x59a0; host.cpu.sp=0xec;
                                ram[4]^=1;
                                assert(!theron_v1_startup_low_jp_glyph_step(
                                    &host.bus,&host.cpu,&cycles));
                                memcpy(ram,glyph_ram,sizeof glyph_ram);
                                host.cpu=glyph_cpu;
                                free(dv);
                                for(unsigned j=0;j<2;j++) {
                                    assert(theron_v1_scene_cold_bus_write(&host.bus,
                                        (uint16_t)(0xdaa5+j),original[j]));
                                    assert(theron_v1_scene_cold_bus_write(&host.bus,
                                        (uint16_t)(0xdaac+j),original[2+j]));
                                }
                            }
                        }
                    }
                    if(branch==1) assert(host.cpu.pc==0x4578 && host.cpu.sp==0xf0 &&
                        ram[0x96f+3]==0);
                    if(branch==2) assert(host.cpu.pc==0xdb31 && host.cpu.sp==0xee);
                    if(branch==3) assert(host.cpu.pc==0xd961 && host.cpu.sp==0xec &&
                        ram[0x1ed]==0xe8 && ram[0x1ee]==0xda);
                }
                b.startup_low_jp_resume=false;
                host.cpu=resumed;

            }
            /* Replay the nonempty row's actual pixel call and clipping return. */
            host.bus.mpr[6]=0x69; host.cpu=row_end; memcpy(ram,row_ram,8192);
            assert(theron_v1_startup_b959_call(&host.bus,&host.cpu,&cycles) &&
                cycles==8 && host.cpu.pc==0xb9a1 && host.cpu.sp==0xe5);
            TheronV1SelectedPixelSource pixel;
            assert(theron_v1_selected_pixel_read(raw,(size_t)len,md5,&pixel));
            count=0;
            while(host.cpu.pc!=0xb95b && count++<10000u) {
                if(host.cpu.pc==0xb9bc || host.cpu.pc==0xb9c5) {
                    assert(theron_v1_selected_pixel_transfer_begin(&tia,&pixel,&host.bus,&host.cpu,3));
                    do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
                    while(tr==THERON_NATIVE_TIA_STEP);
                    assert(tr==THERON_NATIVE_TIA_DONE);
                } else if (host.cpu.pc>=0xb9cd && host.cpu.pc<=0xba04) {
                    if(host.cpu.pc==0xb9f3 || host.cpu.pc==0xb9fc) {
                        assert(theron_v1_selected_bitmap_transfer_begin(&bitmap,&tia,&host.bus,&host.cpu,3));
                        do { tr=theron_v1_native_loaded_tia_step(&tia,&host.bus,&host.cpu,&clock,1000); }
                        while(tr==THERON_NATIVE_TIA_STEP);
                        assert(tr==THERON_NATIVE_TIA_DONE);
                    } else assert(theron_v1_selected_bitmap_mask_step(&bitmap,&host.bus,&host.cpu,&cycles));
                } else assert(theron_v1_selected_pixel_step(&pixel,&host.bus,&host.cpu,&cycles) && cycles);
            }
            assert(count<10000 && host.cpu.sp==0xe7);
            count=0;
            do {
                assert(theron_v1_selected_bitmap_tail_step(&rect,&bitmap,&host.bus,&host.cpu,&cycles) && cycles);
            } while(host.cpu.pc!=0xb948 && host.cpu.pc!=0xb959 &&
                host.cpu.pc!=0xb985 && count++<100u);
            assert(count<100 && host.cpu.sp==0xe7);
            free(vdc);
        }
    }
    if(!jp) {
        /* This composed fixture starts from its own RAM state. Earlier
         * source-owner tests reuse the same allocation. */
        memset(ram,0,8192);
        cd[0x36]=0x50;
        /* Original US bank $68: the third rectangle returns through
         * $4F40 to $4ED6, then the combined outline uses both BSR and
         * fallthrough paths. Preserve the observed enclosing far frame. */
        TheronV1NativeBootBridge *probe=calloc(1,sizeof *probe); assert(probe);
        Theron_V1_VdcDevice *vdc=calloc(1,sizeof *vdc); assert(vdc);
        TheronV1VdcDisplayClock display={0};
        TheronV1HostLineClock line={0};
        TheronV1AdpcmSchedule audio={0};
        TheronV1HostAudioClockBridge clock={.line=&line};
        uint8_t control=0;
        theron_v1_vdc_device_init(vdc);
        assert(theron_v1_vdc_display_frame_begin(&display,vdc));
        assert(theron_v1_adpcm_schedule_init(&audio,44100));
        assert(theron_v1_host_line_clock_bind(&line,&display,&control,0,0,scan,NULL));
        assert(theron_v1_host_audio_clock_bind(&clock,&line,&audio));
        probe->stage.runtime.host=host;
        TheronV1SceneColdHost *ph=&probe->stage.runtime.host;
        probe->stage.stage2.host=ph; probe->stage.stage2.audio=&clock;
        probe->phase=BOOT_LOADED; probe->startup_ready=true;
        assert(theron_v1_startup_far_source_read(raw,(size_t)len,md5,
            &probe->startup_far_source));
        probe->startup_far_source.jp=false; probe->speed=THERON_CPU_CLOCK_HIGH;
        assert(theron_v1_startup_after_bat_read(raw,(size_t)len,md5,&probe->startup_after_source));
        /* Original US bank $6C after the $DBB6 far gateway. */
        {
            uint8_t saved_ram[8192],saved_mpr[8];
            uint8_t *saved_cd=malloc(262144); assert(saved_cd);
            memcpy(saved_ram,ram,8192); memcpy(saved_mpr,ph->bus.mpr,8);
            memcpy(saved_cd,cd,262144);
            TheronV1ColdCpu saved_cpu=ph->cpu;
            memset(ram,0,8192);
            static const uint8_t frame[]={0x27,0x46,0x6a,0xba,0xdb,0x7d,0x45,
                0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,
                0x07,0x42,0x3f,0x40};
            memcpy(ram+0x1ea,frame,sizeof frame);
            ram[0]=0x68; ram[0x9f]=7;
            ph->bus.mpr[2]=0x68; ph->bus.mpr[3]=0x6f; ph->bus.mpr[4]=0x70;
            ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6c;
            ph->cpu=(TheronV1ColdCpu){.pc=0xd1f2,.sp=0xe9};
            probe->startup_low_us_restore=true; probe->startup_phase=START_IDLE;
            assert(lub_us_d1f2_frame(&ph->bus));
            ram[0x1ed]^=1; assert(!lub_us_d1f2_frame(&ph->bus)); ram[0x1ed]^=1;
            unsigned n=0;
            while(ph->cpu.pc!=0xd1f6u && n++<150u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                if(n==1) assert(ph->cpu.pc==0x4540u && ph->cpu.sp==0xe7u &&
                    ram[0x1e8]==0xf4 && ram[0x1e9]==0xd1 && probe->remaining==21u);
            }
            assert(n<150u && ph->cpu.sp==0xe7u && lub_word(&ph->bus,0x21e8u,0x457du) &&
                lub_us_d1f2_frame(&ph->bus));
            memcpy(ram,saved_ram,8192); memcpy(cd,saved_cd,262144); free(saved_cd);
            memcpy(ph->bus.mpr,saved_mpr,8); ph->cpu=saved_cpu;
            probe->startup_low_us_restore=false; probe->remaining=0;
        }
        ph->bus.mpr[2]=0x68; ph->bus.mpr[3]=0x6f;
        ph->bus.mpr[4]=0x70; ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x69;
        const uint8_t outer[]={0x27,0x46,0x6a,0xd3,0xd9,0x7d,0x45,0xfb,
            0xda,0x7d,0x45,0x6f,0xce,0x7d,0x45,0xbc,0xcc,0x7d,0x45,
            0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1e6,outer,sizeof outer);
        ram[0x1e4]=0xc7; ram[0x1e5]=0x4e;
        ram[0]=0x68; ram[0x8b]=0; ram[0xba]=0; ram[0xbb]=0;
        /* Saved outer and inner one-byte inline contexts. */
        ram[0x3fe]=1; /* enclosing inline descriptor */
        ram[0xd6]=3; ram[0x300]=1; ram[0x301]=0; ram[0x302]=1;
        ph->cpu=(TheronV1ColdCpu){.pc=0x4f40,.sp=0xe3,.p=0,.a=1};
        assert(theron_v1_selected_pixel_read(raw,(size_t)len,md5,&probe->startup_pixel_source));
        assert(theron_v1_selected_bitmap_read(raw,(size_t)len,md5,&probe->startup_bitmap_source));
        assert(theron_v1_selected_rect_address_read(raw,(size_t)len,md5,&probe->startup_rect_source));
        assert(theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
        ram[0x1e6]^=1; assert(!theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu)); ram[0x1e6]^=1;
        unsigned n=0,returns=0,bsr=0,second=0,combined=0,fall=0,exit_count=0;
        while(!(exit_count && ph->cpu.pc==0xccbdu) && n++<4000000u) {
            exit_count+=ph->cpu.pc==0xdbc6u;
            returns+=ph->cpu.pc==0x4f40;
            bsr+=ph->cpu.pc==0x4ee0 || ph->cpu.pc==0x4eec;
            second+=ph->cpu.pc==0x4f38;
            combined+=ph->cpu.pc==0x4f0b;
            fall+=ph->cpu.pc==0x4f0b && ph->cpu.sp==0xe5;
            if(ph->cpu.pc==0x4f0b) {
                assert(theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
                ram[0x1e6]^=1; assert(!theron_v1_startup_4f30_owns(&ph->bus,&ph->cpu));
                ram[0x1e6]^=1;
            }
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "US combined outline stopped %04x sp %02x rr %d n %u\n",
                ph->cpu.pc,ph->cpu.sp,rr,n);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(n<4000000u && returns==3 && bsr==2 && second==2 &&
            combined==3 && fall==1 && exit_count==1 && ph->cpu.sp==0xf6 && ram[0xd6]>0 && ph->bus.mpr[6]==0x6a &&
            !probe->startup_low_us_restore && !probe->tia.active);
        /* Exercise the alternate $DBC6 exit with the real inline frame.
         * The preceding composed loop proves the same original code bank.
         * Nonzero $B9 bit 7 selects the $D6AF call. */
        const uint8_t exit_outer[]={0x70,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,
            0xbc,0xcc,0x7d,0x45,0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1ed,exit_outer,sizeof exit_outer);
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6a;
        ram[0xb9]=0x80; ram[0xbb]=0;
        probe->startup_low_us_resume=true; probe->startup_low_us_restore=false;
        ph->cpu=(TheronV1ColdCpu){.pc=0xdbc6,.sp=0xee,.p=0};
        unsigned exit_steps=0;
        while(ph->cpu.pc!=0x4540u && exit_steps++<20u) {
            probe->remaining=0;
            unsigned oldpc=ph->cpu.pc;
            TheronV1BootBridgeResult res=theron_v1_native_boot_bridge_step(probe,1000);
            if(res!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"EXIT fail %04x -> %04x sp %02x rr %d step %u\n",oldpc,ph->cpu.pc,ph->cpu.sp,res,exit_steps);
            assert(res==THERON_BOOT_BRIDGE_STEP);
        }
        assert(exit_steps<20u && ph->cpu.sp==0xeau &&
            ram[0x1eb]==0xb1 && ram[0x1ec]==0xd6 &&
            ram[0x1ed]==0xd2 && ram[0x1ee]==0xdb);
        /* Run the real inline helper and resume the selected draw body. */
        /* Controlled nonzero tile attribute selects the index JSR. */
        ram[0x978]=1;
        unsigned draw_steps=0;
        while(ph->cpu.pc!=0x5b99u && draw_steps++<200u) {
            unsigned oldpc=ph->cpu.pc; probe->remaining=0;
            TheronV1BootBridgeResult res=theron_v1_native_boot_bridge_step(probe,1000);
            if(res!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "DRAW fail %04x -> %04x sp %02x rr %d step %u\n",
                oldpc,ph->cpu.pc,ph->cpu.sp,res,draw_steps);
            assert(res==THERON_BOOT_BRIDGE_STEP);
        }
        assert(draw_steps<200u);
        assert(ph->cpu.pc==0x5b99u && ph->cpu.sp==0xe8u &&
            ram[0x1e9]==0xc6 && ram[0x1ea]==0xd6 &&
            ram[0x1eb]==0x7d && ram[0x1ec]==0x45);
        assert(ram[0x1ed]==0xd2 && ram[0x1ee]==0xdb);
        /* A corrupted enclosing return must reject the new draw call. */
        ph->cpu=(TheronV1ColdCpu){.pc=0xd6af,.sp=0xec,.p=0};
        ram[0x1ed]^=1; probe->remaining=0;
        unsigned exit_cycles=0;
        assert(!lub_exit_draw_call(&ph->bus,&ph->cpu,&exit_cycles));
        ram[0x1ed]^=1;
        /* Replay the empty-tile branch through its synthetic $457D
         * return and the reverse-copy restore. The one-byte copy buffer
         * is controlled fixture RAM, not a game asset. */
        memset(ram,0,8192);
        ram[0]=0x68; /* mapper base read by the far trampoline */
        memcpy(ram+0x1ed,exit_outer,sizeof exit_outer);
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6a;
        ram[0xb9]=0x80; ram[0xbb]=0;
        ph->cpu=(TheronV1ColdCpu){.pc=0xdbc6,.sp=0xee,.p=0};
        unsigned empty_steps=0, restores=0, copies=0;
        while(ph->cpu.pc!=0xcc85u && empty_steps++<400u) {
            if(ph->cpu.pc==0x457eu) {
                ++restores;
                /* $4584 reads $22FF+Y after LDY $D6. */
                ram[0x2ffu+ram[0xd6]]=1;
            }
            if(ph->cpu.pc==0x4599u) ++copies;
            unsigned oldpc=ph->cpu.pc; probe->remaining=0;
            TheronV1BootBridgeResult res=theron_v1_native_boot_bridge_step(probe,1000);
            if(res!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "EMPTY fail %04x -> %04x sp %02x rr %d step %u\n",
                oldpc,ph->cpu.pc,ph->cpu.sp,res,empty_steps);
            assert(res==THERON_BOOT_BRIDGE_STEP);
        }
        assert(empty_steps<400u && restores==1 && copies==1 &&
            ph->cpu.pc==0xcc85u && ph->bus.mpr[6]==0x6bu &&
            ram[0x1ef]==0x7d && ram[0x1f0]==0x45);
        /* The $CC85 target consumes the inline length/address and
         * returns through the far gateway to the original $DBD8 caller. */
        assert(ph->cpu.sp==0xe9u && probe->startup_low_us_resume);
        ram[0xe21]=0; /* $CC9C's authentic zero-result branch. */
        unsigned cc85_steps=0, cc85_copy=0, cc85_restore=0;
        while(ph->cpu.pc!=0x46ffu && ph->cpu.pc!=0xdbd8u && cc85_steps++<1000u) {
            if(ph->cpu.pc==0x457eu) {
                ++cc85_restore;
                ram[0x2ffu+ram[0xd6]]=1;
            }
            if(ph->cpu.pc==0x4576u) ++cc85_copy;
            unsigned oldpc=ph->cpu.pc; probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "CC85 fail %04x -> %04x sp %02x rr %d step %u\n",
                oldpc,ph->cpu.pc,ph->cpu.sp,rr,cc85_steps);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(cc85_steps<1000u &&
            ((ph->cpu.pc==0x46ffu && ph->cpu.sp==0xe5u && ph->bus.mpr[6]==0x6bu) ||
             (ph->cpu.pc==0xdbd8u && cc85_restore==1 && ph->cpu.sp==0xeeu &&
              ph->bus.mpr[6]==0x6au)));
        assert(ph->cpu.pc==0xdbd8u && probe->startup_low_us_resume);
        /* Resume the post-far caller with both $BA branch outcomes. */
        for(unsigned pass=0;pass<2;pass++) {
            TheronV1ColdCpu saved_cpu=ph->cpu;
            uint8_t saved_ba=ram[0xba],saved_b9=ram[0xb9],saved_bb=ram[0xbb];
            ram[0xba]=pass?1:0; ram[0xb9]=2;
            unsigned n=0;
            while(ph->cpu.pc!=0xdbe7u && n++<20u) {
                probe->remaining=0;
                unsigned pc=ph->cpu.pc;
                TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"DBD8 fail %04x sp%02x rr%d pass%u\n",pc,ph->cpu.sp,rr,pass);
                assert(rr==THERON_BOOT_BRIDGE_STEP);
            }
            assert(n<20u && ph->cpu.sp==0xeeu && ram[0xb9]==(pass?0x42:2));
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==0x457eu && ph->cpu.sp==0xf0u);
            if(pass==1) {
                unsigned unwind=0, restores=0, ccbd=0;
                while(ph->cpu.pc!=0x4628u && unwind++<300u) {
                    if(ph->cpu.pc==0x457eu) {
                        ++restores;
                        ram[0x2ffu+ram[0xd6]]=1;
                    }
                    if(ph->cpu.pc==0xccbdu) ++ccbd;
                    unsigned pc=ph->cpu.pc;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                    if(rr!=THERON_BOOT_BRIDGE_STEP)
                        fprintf(stderr,"unwind fail %04x sp%02x rr%d step%u\n",pc,ph->cpu.sp,rr,unwind);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(unwind<300u && restores==3u && ccbd==1u &&
                    ph->cpu.pc==0x4628u && ph->cpu.sp==0xfau && ph->bus.mpr[6]==0x6au);
                unsigned ret=0;
                while(ph->cpu.pc!=0x4208u && ret++<20u) {
                    unsigned pc=ph->cpu.pc;
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                    if(rr!=THERON_BOOT_BRIDGE_STEP)
                        fprintf(stderr,"outer return fail %04x sp%02x rr%d\n",pc,ph->cpu.sp,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(ret<20u && ph->cpu.sp==0xfdu && ph->bus.mpr[6]==0x69u &&
                    !probe->startup_low_us_resume && probe->startup_phase==START_SCENE_REFRESH);
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==0x420bu);
                /* The BSR enters the existing timed scene owner. Preserve
                 * its real return frame and run the clocked first TII. */
                TheronV1NativeGameTimed *saved_game=malloc(sizeof *saved_game);
                assert(saved_game);
                *saved_game=probe->game;
                bool saved_bound=probe->stage.stage2.bound;
                probe->stage.stage2.bound=true;
                assert(theron_v1_native_game_timed_bind(&probe->game,&probe->stage.stage2,
                    sample_irq,probe,ph->cpu.p));
                assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
                    &probe->game.scene_main_source));
                probe->game.scene_main_enabled=true;
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(ph->cpu.pc==0x4213u && ph->cpu.sp==0xfbu &&
                    ram[0x1fc]==0x0cu && ram[0x1fd]==0x42u);
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                assert(probe->startup_scene_active && ph->cpu.pc==0x4213u);
                unsigned scene_steps=0;
                while(ph->cpu.pc!=0x5d7du && scene_steps++<100u) {
                    probe->remaining=0;
                    TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                    if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                        "scene prefix fail %04x sp%02x rr%d\n",ph->cpu.pc,ph->cpu.sp,rr);
                    assert(rr==THERON_BOOT_BRIDGE_STEP);
                }
                assert(scene_steps<100u && ph->cpu.sp==0xfbu && ram[0x45]==ram[0x40] &&
                    ram[0x46]==ram[0x41] && ph->cpu.x==0xffu && ph->cpu.y==0);
                probe->game=*saved_game;
                free(saved_game);
                probe->stage.stage2.bound=saved_bound;
                probe->startup_scene_active=false;
                probe->startup_phase=START_IDLE;
                break;
            }
            ph->cpu=saved_cpu; ram[0xba]=saved_ba; ram[0xb9]=saved_b9; ram[0xbb]=saved_bb;
        }
        (void)cc85_copy;
        /* Alternate $DB93 uses the resident $48B6 target, not the
         * following bytes as opcodes. Exercise the public bridge through
         * the real gateway and the nested wait JSR. The callee completion
         * below is an explicit RTS-frame fixture. */
        memset(ram,0,8192);
        memcpy(ram+0x1ef,outer+9,sizeof outer-9);
        ram[0]=0x68;
        ph->bus.mpr[2]=0x68; ph->bus.mpr[3]=0x6f;
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6a;
        ph->cpu=(TheronV1ColdCpu){.pc=0xdb93,.sp=0xee,.a=0x5a,.p=0};
        probe->startup_low_us_resume=true; probe->startup_low_us_restore=false;
        probe->startup_phase=START_IDLE;
        unsigned steps=0;
        while(ph->cpu.pc!=0x48b6u && steps++<100u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<100 && ph->cpu.sp==0xe9 && ph->bus.mpr[6]==0x6a &&
            ram[0x1ea]==0x27 && ram[0x1eb]==0x46 && ram[0x1ed]==0x97 &&
            ram[0x1ee]==0xdb);
        ram[0x1ee]^=1; unsigned ticks=0;
        assert(!lub_db93_target_step(&ph->bus,&ph->cpu,&ticks)); ram[0x1ee]^=1;
        probe->remaining=0;
        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(ph->cpu.pc==0x48b8 && ram[0x8a]==0x5a);
        probe->remaining=0;
        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        assert(ph->cpu.pc==0x452c && ph->cpu.sp==0xe7 &&
            ram[0x1e8]==0xba && ram[0x1e9]==0x48);
        /* Complete the target with the authenticated gateway's RTS frame. */
        ph->cpu.pc=0x4628; ph->cpu.sp=0xeb;
        probe->startup_phase=START_IDLE; /* fixture completed wait and target RTS */
        steps=0;
        while(ph->cpu.pc!=0xdb98u && steps++<20u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20 && ph->cpu.sp==0xee && ph->bus.mpr[6]==0x6a);
        /* Replay the same source call with the real wait owner. A timer
         * change between LDA and CMP models the IRQ's observable update;
         * the wait, mapper, and following instructions execute normally. */
        memset(ram,0,8192);
        memcpy(ram+0x1ef,outer+9,sizeof outer-9);
        ram[0]=0x68;
        ph->bus.mpr[6]=0x6a;
        ph->cpu=(TheronV1ColdCpu){.pc=0xdb93,.sp=0xee,.a=0x5a,.p=0};
        probe->startup_low_us_resume=true;
        probe->startup_low_us_restore=false;
        probe->startup_low_us_wait_draw_active=false;
        probe->startup_phase=START_IDLE;
        assert(theron_v1_startup_wait_source_read(raw,(size_t)len,md5,
            &probe->startup_wait_source));
        steps=0;
        bool ticked=false;
        uint8_t expected[5];
        for(unsigned i=0;i<5;i++)
            assert(lub_r(&ph->bus,(uint16_t)(0x4919u+4u*i+(i>=2 ? 0x5au : 0u)),&expected[i]));
        while(ph->cpu.pc!=0xb9a3u && steps++<150u) {
            if(ph->cpu.pc==0x48d8u) {
                unsigned ticks=0;
                ram[0x1ed]^=1;
                assert(!lub_wait_draw_tail(&ph->bus,&ph->cpu,&ticks));
                ram[0x1ed]^=1;
            }
            if(ph->cpu.pc==0x4531u && !ticked) {
                ram[0x8b7]++; ticked=true;
            }
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "US wait draw stopped %04x sp %02x steps %u",ph->cpu.pc,ph->cpu.sp,steps);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
            if(ph->cpu.pc==0x48bbu) {
                assert(probe->startup_low_us_wait_draw_active);
                ram[0x1ed]^=1; unsigned ticks=0;
                assert(!lub_wait_draw_step(&ph->bus,&ph->cpu,&ticks));
                ram[0x1ed]^=1;
            }
        }
        assert(steps<150 && ticked && ph->cpu.sp==0xe6 &&
            ph->bus.mpr[5]==0x70 && ph->bus.mpr[6]==0x69 && ram[7]==7 &&
            probe->startup_low_us_wait_draw_active);
        for(unsigned i=0;i<2;i++) {
            uint8_t v=0;
            assert(lub_r(&ph->bus,(uint16_t)(0x4906u+i),&v) && v==expected[i]);
            assert(lub_r(&ph->bus,(uint16_t)(0x4915u+i),&v) && v==expected[i]);
        }
        for(unsigned i=0;i<3;i++) {
            uint8_t v=0;
            assert(lub_r(&ph->bus,(uint16_t)(0x4911u+i),&v) && v==expected[i+2]);
        }
        assert(ram[0x1e7]==0x04 && ram[0x1e8]==0x49);
        /* The bitmap copies live RAM before the inline helper JSR. */
        uint8_t bitmap[21];
        memcpy(bitmap,ram+0xa7,sizeof bitmap);
        ram[0x1e7]^=1; assert(!lub_wait_bitmap_frame(&ph->bus,&ph->cpu));
        ram[0x1e7]^=1;
        steps=0;
        while(ph->cpu.pc!=0x5983u && steps++<200u) {
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,
                "US bitmap wait stopped %04x sp %02x steps %u",ph->cpu.pc,ph->cpu.sp,steps);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<200 && ph->cpu.sp==0xe4 && !probe->tia.active &&
            probe->startup_low_us_wait_draw_active &&
            ram[0x1e5]==0xac && ram[0x1e6]==0xb9 &&
            !memcmp(ram+0xf09,bitmap,sizeof bitmap));
        uint8_t saved_x=ram[0x1e9];
        ram[0x1e7]^=1; unsigned helper_ticks=0;
        assert(!lub_wait_bitmap_helper(&ph->bus,&ph->cpu,&helper_ticks));
        ram[0x1e7]^=1;
        steps=0;
        while(ph->cpu.pc!=0xb9adu && steps++<50u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<50 && ph->cpu.sp==0xe6 &&
            probe->startup_low_us_wait_draw_active &&
            ram[1]==0x04 && ram[2]==0x49 && ram[3]==0xad && ram[4]==0xb9 &&
            ram[0x1e7]==0 && ram[0x1e8]==0 && ram[0x1e9]==saved_x);
        /* Retain the live pre-branch state for the alternate zero-width
         * path after the ordinary composed path completes. */
        TheronV1ColdCpu bitmap_cpu=ph->cpu;
        uint8_t bitmap_ram[8192];
        memcpy(bitmap_ram,ram,sizeof bitmap_ram);
        uint8_t packed[21];
        memcpy(packed,ram+0xf09,sizeof packed);
        /* Run the real bitmap prefix through the public bridge. A damaged
         * outer frame must be rejected before the first store. */
        unsigned body_ticks=0;
        ram[0x1ed]^=1;
        assert(!lub_wait_bitmap_body_step(&ph->bus,&ph->cpu,&body_ticks));
        ram[0x1ed]^=1;
        steps=0;
        while(ph->cpu.pc!=0xb946u && ph->cpu.pc!=0xba08u && steps++<30u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<30 && probe->startup_low_us_wait_draw_active &&
            ph->cpu.pc==0xb946u && ph->cpu.sp==0xe4 &&
            ram[0x1e5]==0xc8 && ram[0x1e6]==0xb9);
        ram[0x1e5]^=1; assert(!lub_wait_rectangle_step(&ph->bus,&ph->cpu,&body_ticks));
        ram[0x1e5]^=1;
        steps=0;
        while(ph->cpu.pc!=0xb962u && steps++<30u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<30 && ph->cpu.sp==0xe4 && probe->startup_low_us_wait_draw_active &&
            ram[0x1e5]==0xca && ram[0x1e6]==0xb9);
        ram[0x1e5]^=1;
        assert(!lub_wait_scan_step(&ph->bus,&ph->cpu,&body_ticks));
        ram[0x1e5]^=1;
        unsigned transfers=0,children=0;
        bool carry_test=false,carry_done=false;
        steps=0;
        while(ph->cpu.pc!=0xb9cbu && steps++<20000u) {
            /* Exercise both nonzero row counts with controlled operands.
             * The instructions and transfer bytes remain original US data. */
            if(ph->cpu.pc==0xb962u) { ram[0xba]=0x18; ram[0xbb]=0x10; }
            if(ph->cpu.pc==0xb97bu || ph->cpu.pc==0xb98fu) ++transfers;
            if(ph->cpu.pc==0xb92cu || ph->cpu.pc==0xb93au) ++children;
            if(ph->cpu.pc==0xb93au && !carry_test) {
                ram[0xb4]=0xf8; ram[0xb5]=0x22; carry_test=true;
            }
            if(ph->cpu.pc==0xb945u && carry_test && !carry_done) {
                assert(ram[0xb5]==0x23); carry_done=true;
            }
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000 && ph->cpu.pc==0xb9cb && ph->cpu.sp==0xe6 &&
            probe->startup_low_us_wait_draw_active && !probe->tia.active &&
            transfers==2 && children==5 && carry_done);
        /* The first scan returns to $B9CB and calls the pixel writer. */
        unsigned resume_steps=0; bool pixel_call=false;
        while(ph->cpu.pc!=0xb9deu && resume_steps++<10000u) {
            pixel_call |= ph->cpu.pc==0xba24u;
            probe->remaining=0;
            if(theron_v1_native_boot_bridge_step(probe,1000)!=THERON_BOOT_BRIDGE_STEP) {
                fprintf(stderr,"resume failed pc=%04x sp=%02x p=%02x\n",
                    ph->cpu.pc,ph->cpu.sp,ph->cpu.p);
                assert(false);
            }
        }
        assert(resume_steps<10000u && pixel_call && ph->cpu.sp==0xe6 &&
            probe->startup_low_us_wait_draw_active);
        unsigned tail_steps=0;
        while(ph->cpu.pc!=0x490au && tail_steps++<10000u) {
            probe->remaining=0;
            if(theron_v1_native_boot_bridge_step(probe,1000)!=THERON_BOOT_BRIDGE_STEP) {
                fprintf(stderr,"tail failed pc=%04x sp=%02x p=%02x\n",
                    ph->cpu.pc,ph->cpu.sp,ph->cpu.p);
                assert(false);
            }
        }
        assert(tail_steps<10000u && ph->cpu.sp==0xe8 &&
            probe->startup_low_us_wait_draw_active && ram[3]==0x0a && ram[4]==0x49);
        /* Re-enter from the same authentic frame with a zero width. The
         * mapped descriptor is a controlled branch operand. */
        memcpy(ram,bitmap_ram,sizeof bitmap_ram);
        ph->cpu=bitmap_cpu;
        probe->startup_low_us_wait_draw_active=true;
        probe->remaining=0;
        assert(lub_w(&ph->bus,0x4908,0));
        steps=0;
        while(ph->cpu.pc!=0xba08u && steps++<30u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<30 && ph->cpu.sp==0xe6);
        ram[0x1ed]^=1;
        assert(!lub_wait_zero_tii(&probe->tia,&ph->bus,&ph->cpu,3));
        ram[0x1ed]^=1;
        uint8_t oldlo=ram[0x1e7],oldhi=ram[0x1e8];
        steps=0;
        while(ph->cpu.pc!=0x490au && steps++<30u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<30 && ph->cpu.sp==0xe8 && !probe->tia.active &&
            probe->startup_low_us_wait_draw_active && ram[1]==oldlo &&
            ram[2]==oldhi && ram[3]==0x0a && ram[4]==0x49 &&
            !memcmp(ram+0xa7,packed,sizeof packed));
        TheronV1ColdCpu inline_cpu=ph->cpu;
        uint8_t inline_mpr[8]; memcpy(inline_mpr,ph->bus.mpr,sizeof inline_mpr);
        uint8_t inline_ram[8192]; memcpy(inline_ram,ram,sizeof inline_ram);
        steps=0;
        while(ph->cpu.pc!=0xc1dfu && ph->cpu.pc!=0x4628u && steps++<12u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<8 && ph->cpu.pc==(ram[0x1e9]&0x80u?0x4628u:0xc1dfu));
        if(ph->cpu.pc==0xc1dfu)
            assert(ph->cpu.sp==0xe6 && ram[0x1e7]==0x10 && ram[0x1e8]==0x49);
        else assert(ph->cpu.sp==0xeb);
        assert(ph->cpu.pc==0xc1dfu && probe->startup_low_us_wait_nested_active);
        unsigned nested_ticks=0;
        ram[0x1e7]^=1;
        assert(!lub_wait_nested_call(&ph->bus,&ph->cpu,&nested_ticks));
        ram[0x1e7]^=1;
        steps=0;
        while(ph->cpu.pc!=0xc39eu && steps++<60u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<60 && ph->cpu.sp==0xe4 &&
            probe->startup_low_us_wait_nested_active && probe->startup_low_us_wait_draw_active &&
            ram[0x1e5]==0xe4 && ram[0x1e6]==0xc1 && ram[1]==0x10 && ram[2]==0x49 &&
            ram[3]==0xe2 && ram[4]==0xc1);
        ram[0x1e5]^=1;
        assert(!lub_wait_clip_tai(&probe->tia,&ph->bus,&ph->cpu,3));
        ram[0x1e5]^=1;
        TheronV1ColdCpu clip_cpu=ph->cpu;
        uint8_t clip_expected[32],src_lo,src_hi;
        assert(lub_r(&ph->bus,0xc39f,&src_lo) && lub_r(&ph->bus,0xc3a0,&src_hi));
        for(unsigned j=0;j<32;j++)
            assert(lub_r(&ph->bus,(uint16_t)((src_lo|((unsigned)src_hi<<8))+(j&1u)),
                &clip_expected[j]));
        steps=0;
        while(ph->cpu.pc!=0xc200u && steps++<8u) {
            probe->remaining=0;
            int clip_result=theron_v1_native_boot_bridge_step(probe,1000);
            if(clip_result!=THERON_BOOT_BRIDGE_STEP)
                fprintf(stderr,"clip result %d pc=%04x sp=%02x p=%02x frame=%d tia=%d\n",
                  clip_result,ph->cpu.pc,ph->cpu.sp,ph->cpu.p,
                  lub_wait_clip_frame(&ph->bus,&ph->cpu),probe->tia.active);
            assert(clip_result==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<8 && ph->cpu.sp==0xe2 && !probe->tia.active &&
            probe->startup_low_us_wait_nested_active && probe->startup_low_us_wait_draw_active &&
            ph->cpu.a==clip_cpu.a && ph->cpu.x==clip_cpu.x && ph->cpu.y==clip_cpu.y &&
            ram[0x1e3]==0xa7 && ram[0x1e4]==0xc3 && !memcmp(ram+0x62,clip_expected,32));
        assert(theron_v1_native_scene_clip_descriptor_read(raw,(size_t)len,md5,
            &probe->game.scene_clip_descriptor));
        ram[0x1e5]^=1;
        assert(!lub_wait_clip_descriptor_frame(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        steps=0; bool mapper=false, descriptor=false;
        while(ph->cpu.pc!=0xc3a8u && steps++<2000u) {
            mapper |= ph->cpu.pc==0x44edu;
            descriptor |= ph->cpu.pc==0xc247u;
            probe->remaining=0;
            if(theron_v1_native_boot_bridge_step(probe,1000)!=THERON_BOOT_BRIDGE_STEP) {
                fprintf(stderr,"clip descriptor stopped pc=%04x sp=%02x p=%02x a=%02x mpr=%02x,%02x,%02x frame=%d zp=%02x%02x %02x%02x stack=%02x%02x %02x%02x %02x%02x\n",
                    ph->cpu.pc,ph->cpu.sp,ph->cpu.p,ph->cpu.a,ph->bus.mpr[3],
                    ph->bus.mpr[4],ph->bus.mpr[6],
                    lub_wait_clip_descriptor_frame(&ph->bus,&ph->cpu),ram[2],ram[1],
                    ram[4],ram[3],ram[0x1e1],ram[0x1e2],ram[0x1e3],ram[0x1e4],
                    ram[0x1e5],ram[0x1e6]);
                assert(false);
            }
        }
        assert(steps<2000 && mapper && descriptor && ph->cpu.sp==0xe4 &&
            probe->startup_low_us_wait_nested_active && !probe->startup_low_us_wait_draw_active);
        assert(theron_v1_native_scene_clip_bounds_read(raw,(size_t)len,md5,
            &probe->game.scene_clip_bounds));
        assert(lub_wait_clip_bounds_frame(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        assert(!lub_wait_clip_bounds_frame(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        steps=0;
        while(probe->startup_low_us_wait_nested_active && ph->cpu.pc!=0xc1e5u && steps++<2000u) {
            probe->remaining=0;
            if(theron_v1_native_boot_bridge_step(probe,1000)!=THERON_BOOT_BRIDGE_STEP) {
                fprintf(stderr,"bounds stopped pc=%04x sp=%02x p=%02x frame=%d\n",
                  ph->cpu.pc,ph->cpu.sp,ph->cpu.p,lub_wait_clip_bounds_frame(&ph->bus,&ph->cpu));
                assert(false);
            }
        }
        assert(steps<2000 && ((ph->cpu.pc==0xc1e5u && ph->cpu.sp==0xe6u) ||
                             (ph->cpu.pc==0xc3f8u && ph->cpu.sp==0xe4u)));
        if(ph->cpu.pc==0xc1e5u) {
            assert(probe->startup_low_us_wait_nested_active && (ph->cpu.p&2u));
            ram[0x1ea]^=1;
            assert(!lub_wait_clip_caller_frame(&ph->bus,&ph->cpu));
            /* The saved pointer is data, so corrupt a fixed outer frame byte. */
            ram[0x1ea]^=1;
            /* Also exercise the nonzero branch and its clocked TII. */
            TheronV1ColdCpu saved_cpu=ph->cpu;
            uint8_t saved_ram[8192],saved_mpr[8];
            memcpy(saved_ram,ram,sizeof saved_ram);
            memcpy(saved_mpr,ph->bus.mpr,sizeof saved_mpr);
            ph->cpu.p&=(uint8_t)~2u;
            steps=0;
            while(ph->cpu.pc!=0xc515u && steps++<20u) {
                probe->remaining=0;
                int r=theron_v1_native_boot_bridge_step(probe,1000);
                if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"NONZERO fail pc=%04x sp=%02x p=%02x frame=%d tia=%d r=%d\n",ph->cpu.pc,ph->cpu.sp,ph->cpu.p,lub_wait_clip_caller_frame(&ph->bus,&ph->cpu),probe->tia.active,r);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<20 && ph->cpu.sp==0xe3u && !probe->tia.active &&
                !memcmp(ram+0x897,ram+0x90,4) && ram[0x1e4]==0xf3 && ram[0x1e5]==0xc1);
            memcpy(ram,saved_ram,sizeof saved_ram);
            memcpy(ph->bus.mpr,saved_mpr,sizeof saved_mpr); ph->cpu=saved_cpu;
            /* Restore ownership along with the saved CPU and memory. */
            probe->startup_low_us_wait_bitmap_active=false;
            probe->startup_low_us_wait_tile_active=false;
            probe->startup_low_us_wait_planes_active=false;
            probe->startup_low_us_wait_address_active=false;
            probe->startup_low_us_wait_vdc_active=false;
            probe->startup_low_us_wait_cursor_active=false;
            probe->startup_low_us_wait_row_active=false;
            probe->startup_low_us_wait_row_resume_active=false;
            probe->startup_low_us_wait_row_skip_active=false;
            probe->startup_low_us_wait_finish_active=false;
            probe->startup_low_us_wait_nested_active=true;
            steps=0;
            while(probe->startup_low_us_wait_nested_active && steps++<100u) {
                probe->remaining=0;
                int r=theron_v1_native_boot_bridge_step(probe,1000);
                if(r!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"ZERO fail pc=%04x sp=%02x p=%02x frame=%d tia=%d r=%d\n",ph->cpu.pc,ph->cpu.sp,ph->cpu.p,lub_wait_clip_caller_frame(&ph->bus,&ph->cpu),probe->tia.active,r);
                assert(r==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<100 && ph->cpu.sp==0xebu && ph->cpu.pc==0x4628u);
            assert(probe->startup_low_us_restore && probe->startup_phase==START_RESTORE);
            steps=0;
            while(ph->cpu.pc!=0xdb98u && steps++<20u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps<20 && ph->cpu.sp==0xeeu && ph->bus.mpr[6]==0x6au &&
                probe->startup_low_us_resume && !probe->startup_low_us_restore);
            assert(lub_wait_clip_post_frame(&ph->bus,&ph->cpu));
            ram[0x1ef]^=1;
            assert(!lub_wait_clip_post_frame(&ph->bus,&ph->cpu));
            ram[0x1ef]^=1;
            /* Exercise all source branches after the real gateway restore.
             * The data inputs select branches without changing the caller frame. */
            TheronV1ColdCpu post_cpu=ph->cpu;
            uint8_t post_ram[8192]; memcpy(post_ram,ram,sizeof post_ram);
            static const struct { uint8_t b9,ba,d05,d03,d2f8; uint16_t end; } paths[]={
                {0,1,1,1,1,0xdbc6}, {8,0,1,1,1,0xdbc6},
                {8,1,1,1,1,0xc650}, {8,1,0,0,1,0xc661},
                {8,1,0,1,0,0xdbc6}, {8,1,0,1,1,0xdbb6}};
            for(unsigned k=0;k<sizeof paths/sizeof paths[0];k++) {
                memcpy(ram,post_ram,sizeof post_ram); ph->cpu=post_cpu;
                probe->startup_low_us_resume=true;
                assert(lub_w(&ph->bus,0x20b9,paths[k].b9) &&
                       lub_w(&ph->bus,0x20ba,paths[k].ba) &&
                       lub_w(&ph->bus,0x2e05,paths[k].d05) &&
                       lub_w(&ph->bus,0x2e03,paths[k].d03) &&
                       lub_w(&ph->bus,0x2df8,paths[k].d2f8));
                unsigned path_steps=0;
                while(probe->startup_low_us_resume && ph->cpu.pc!=0xc650u &&
                      ph->cpu.pc!=0xc661u && ph->cpu.pc!=0xdbc6u && path_steps++<20u) {
                    probe->remaining=0;
                    assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                }
                assert(path_steps<20u);
                assert(ph->cpu.pc==paths[k].end);
                if(paths[k].end==0xc650u || paths[k].end==0xc661u) {
                    assert(ph->cpu.sp==0xecu);
                    assert(lub_word(&ph->bus,0x21ed,paths[k].end==0xc650u?0xdba9:0xdbbf));
                } else assert(ph->cpu.sp==0xeeu);
                if(paths[k].end==0xdbc6u) {
                    TheronV1ColdCpu exit_cpu=ph->cpu;
                    uint8_t exit_ram[8192]; memcpy(exit_ram,ram,sizeof exit_ram);
                    for(unsigned v=0;v<2;v++) {
                        memcpy(ram,exit_ram,sizeof exit_ram); ph->cpu=exit_cpu;
                        probe->startup_low_us_resume=true;
                        assert(lub_w(&ph->bus,0x20b9,v?0x80:0));
                        ram[0x1ef]^=1; unsigned ticks=0;
                        assert(!lub_wait_clip_exit_step(&ph->bus,&ph->cpu,&ticks));
                        ram[0x1ef]^=1;
                        unsigned count=0;
                        while(probe->startup_low_us_resume && count++<12u) {
                            probe->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(count<12 && ph->cpu.pc==(v?0xdbd0u:0x457eu));
                        assert(ph->cpu.sp==(v?0xeeu:0xf0u));
                    }
                }
                if(paths[k].end==0xc650u || paths[k].end==0xc661u) {
                    /* Exercise both branches of the second callee, keeping
                     * the actual JSR frame and source mapping. */
                    unsigned variants=paths[k].end==0xc661u?2u:1u;
                    TheronV1ColdCpu sub_cpu=ph->cpu;
                    uint8_t sub_ram[8192]; memcpy(sub_ram,ram,sizeof sub_ram);
                    for(unsigned v=0;v<variants;v++) {
                        memcpy(ram,sub_ram,sizeof sub_ram); ph->cpu=sub_cpu;
                        probe->startup_low_us_resume=true;
                        assert(lub_w(&ph->bus,0x2dfa,(uint8_t)v));
                        ram[0x1ed]^=1; unsigned ticks=0;
                        assert(!lub_wait_clip_sub_step(&ph->bus,&ph->cpu,&ticks));
                        ram[0x1ed]^=1;
                        unsigned count=0;
                        while(probe->startup_low_us_resume && ph->cpu.pc!=0x5b62u &&
                              ph->cpu.pc!=0xc12cu && count++<8u) {
                            probe->remaining=0;
                            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                        }
                        assert(count<8u);
                        uint16_t end=paths[k].end==0xc650u?0xc12c:v?0xc66b:0x5b62;
                        assert(ph->cpu.pc==end);
                        if(end==0x5b62u || end==0xc12cu) assert(probe->startup_low_us_resume);
                        if(end!=0xc66bu) {
                            assert(ph->cpu.sp==0xeau);
                            assert(lub_word(&ph->bus,0x21eb,end==0xc12cu?0xc652:0xc67f));
                        } else assert(ph->cpu.sp==0xecu && lub_eq(&ph->bus,0x2e0a,5));
                    }
                }
            }
            memcpy(ram,post_ram,sizeof post_ram); ph->cpu=post_cpu;
            probe->startup_low_us_resume=true;
            steps=0;
            while(ph->cpu.pc!=0xdb9eu && ph->cpu.pc!=0xdbc6u && steps++<8u) {
                probe->remaining=0;
                assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            }
            assert(steps==3 && probe->startup_low_us_resume);

        }
        /* Exercise the negative saved-X exit with the same authentic frame. */
        memcpy(ram,inline_ram,sizeof inline_ram); ph->cpu=inline_cpu;
        memcpy(ph->bus.mpr,inline_mpr,sizeof inline_mpr);
        ram[0x1e9]|=0x80u; probe->startup_low_us_resume=true;
        probe->startup_low_us_wait_draw_active=true;
        probe->startup_low_us_wait_nested_active=false;
        steps=0;
        while(probe->startup_low_us_wait_draw_active && steps++<12u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<8 && ph->cpu.pc==0x4628 && ph->cpu.sp==0xeb && (ph->cpu.x&0x80u));
        for(unsigned frame_variant=0;frame_variant<3;frame_variant++) {
        /* The observed US $4AA9 caller reaches a different $BACD than
         * the JP horizontal writer. Exercise the public bridge, including
         * the clocked copy and the inline trampoline's actual stack. */
        memset(ram,0,8192);
        static const uint8_t live_frame[]={0xab,0x4a,0x27,0x46,0x6a,
            0x19,0xdb,0x7d,0x45,0x6f,0xce,0x7d,0x45,0x7d,0x45,
            0x27,0x46,0x69,0x07,0x42,0x3f,0x40};
        memcpy(ram+0x1e8,live_frame,sizeof live_frame);
        if(frame_variant) {
            memmove(ram+0x1f7,ram+0x1f5,9);
            ram[0x1f5]=0xbc; ram[0x1f6]=0xcc;
            if(frame_variant==2) ram[0x1ed]=0x3c;
        }
        ph->bus.mpr[5]=0x70; ph->bus.mpr[6]=0x6a;
        ph->cpu=(TheronV1ColdCpu){.pc=0xbacd,.sp=0xe7,.p=0,
            .a=1,.x=0x48,.y=1};
        probe->startup_low_us_resume=false;
        probe->startup_low_us_wait_draw_active=false;
        probe->startup_low_us_wait_bacd_active=false;
        /* The live $4AA9 JSR reaches $BACD while the prefix is active. */
        probe->startup_low_us_draw_active=true;
        probe->startup_phase=START_IDLE;
        ram[0x1e8]^=1;
        assert(!lub_wait_bacd_tii(&probe->tia,&ph->bus,&ph->cpu,3));
        ram[0x1e8]^=1;
        assert(lub_w(&ph->bus,0x4aac,1) && lub_w(&ph->bus,0x4aad,0x48));
        uint8_t copied[21]; memcpy(copied,ram+0xa7,sizeof copied);
        steps=0;
        while(ph->cpu.pc!=0xbad9u && steps++<100u) {
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<100 && !probe->startup_low_us_wait_bacd_active &&
            !probe->startup_low_us_draw_active &&
            !probe->tia.active && ph->cpu.sp==0xe7 &&
            !memcmp(ram+0xf09,copied,sizeof copied) && ram[0xb7]==1 &&
            ram[1]==0xab && ram[2]==0x4a && ram[3]==0xd9 && ram[4]==0xba);
        /* Resume the original US descriptor body after the real inline
         * helper. The enclosing $4AA9 call differs from the $4E31 outline. */
        assert(ph->cpu.x==1 && ph->cpu.y==0x48);
        assert(theron_v1_startup_bad9_owns(&ph->bus,&ph->cpu));
        ram[0x1ed]^=1;
        assert(!theron_v1_startup_bad9_owns(&ph->bus,&ph->cpu));
        ram[0x1ed]^=1;
        uint8_t first=0,second_byte=0;
        assert(lub_r(&ph->bus,0x4aac,&first) && lub_r(&ph->bus,0x4aad,&second_byte));
        steps=0;
        while(ph->cpu.pc!=0xb946u && steps++<40u) {
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"live BAD9 stop %04x sp %02x\n",
                ph->cpu.pc,ph->cpu.sp);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<40 && ph->cpu.sp==0xe4 && ram[0x1e5]==0xf6 &&
            ram[0x1e6]==0xba && ram[0xb1]==first && ram[0xaf]==second_byte);
        /* The rectangle's real $BAF6 return remains above the saved Y
         * and the $4AA9 caller frame. Exercise every source instruction. */
        assert(theron_v1_startup_4e44_rect_owns(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        assert(!theron_v1_startup_4e44_rect_owns(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        uint8_t prior_y=ram[0x1e7];
        steps=0;
        while(ph->cpu.pc!=0xb962u && steps++<40u) {
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"live rect stop %04x sp %02x\n",
                ph->cpu.pc,ph->cpu.sp);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<40 && ph->cpu.sp==0xe2 && ram[0x1e3]==0x4a &&
            ram[0x1e4]==0xbb && ram[0x1e7]==prior_y && ph->bus.mpr[6]==0x6a);
        {
        /* Exercise the live $BB4A row return and both arithmetic
         * children with controlled nonzero dimensions. */
        assert(theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
        ram[0x1e3]^=1;
        assert(!theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
        ram[0x1e3]^=1;
        ram[0xba]=0x18; ram[0xbb]=0x10;
        unsigned transfers=0,children=0;
        steps=0;
        while(ph->cpu.pc!=0xbb4bu && steps++<20000u) {
            if(ph->cpu.pc==0xbb42u) {
                /* The same surface preparation is called by the vertical
                 * writer with raw $BBE8, retaining the live $BB16 frame. */
                if(ph->bus.mpr[6]==0x6a && ram[0x1e5]==0x16) {
                    TheronV1ColdCpu saved=ph->cpu;
                    uint8_t saved_ram[8192]; memcpy(saved_ram,ram,sizeof saved_ram);
                    ph->cpu.pc=0xbbe6;
                    unsigned n=0;
                    while(ph->cpu.pc!=0xbbe9u && n++<100u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                    }
                    assert(n<100 && ph->cpu.sp==0xe4);
                    /* The vertical writer calls the shared pointer
                     * increment with its own raw $BBFD return. */
                    ph->cpu.pc=0xbbfbu; n=0;
                    while(ph->cpu.pc!=0xbbfeu && n++<20u) {
                        probe->remaining=0;
                        assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
                        if(ph->cpu.pc==0xb92cu) {
                            assert(theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
                            ram[0x1e3]^=1;
                            assert(!theron_v1_startup_4e44_row_owns(&ph->bus,&ph->cpu));
                            ram[0x1e3]^=1;
                        }
                    }
                    assert(n<20 && ph->cpu.sp==0xe4);
                    memcpy(ram,saved_ram,sizeof saved_ram); ph->cpu=saved;
                }
                assert(theron_v1_startup_bb42_owns(&ph->bus,&ph->cpu));
                ram[0x1e5]^=1;
                assert(!theron_v1_startup_bb42_owns(&ph->bus,&ph->cpu));
                ram[0x1e5]^=1;
            }
            if(ph->cpu.pc==0xb97bu || ph->cpu.pc==0xb98fu) ++transfers;
            if(ph->cpu.pc==0xb92cu || ph->cpu.pc==0xb93au) ++children;
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"live row stop %04x sp %02x\n",
                ph->cpu.pc,ph->cpu.sp);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<20000 && ph->cpu.sp==0xe4 && transfers==2 && children==5 &&
            !probe->tia.active && ph->bus.mpr[6]==0x6a);
        }
        /* The live $BB4B segment retains $BB08 under the writer's
         * $BB51 return. Exercise the clocked writer and one stride loop. */
        assert(theron_v1_startup_bb4b_owns(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        assert(!theron_v1_startup_bb4b_owns(&ph->bus,&ph->cpu));
        ram[0x1e5]^=1;
        assert(theron_v1_native_scene_main_read(raw,(size_t)len,md5,
            &probe->game.scene_main_source));
        ram[0xba]=3; ram[0xbb]=3;
        steps=0; bool writer=false,stride=false,second_writer=false;
        while(ph->cpu.pc!=0xbb09u && steps++<2000u) {
            if(ph->cpu.pc==0xbb68u) {
                if(writer) second_writer=true;
                writer=true;
                assert(theron_v1_startup_bb68_owns(&ph->bus,&ph->cpu));
                ram[0x1e3]^=1;
                assert(!theron_v1_startup_bb68_owns(&ph->bus,&ph->cpu));
                ram[0x1e3]^=1;
            }
            if(ph->cpu.pc==0xbb52u && !stride) { ram[0xb9]=16; ram[0xbb]=0; }
            if(ph->cpu.pc==0xb93au) stride=true;
            if(ph->cpu.pc==0xbb65u) { ram[0xb9]=0; ram[0xbb]=0; }
            probe->remaining=0;
            TheronV1BootBridgeResult rr=theron_v1_native_boot_bridge_step(probe,1000);
                            if(rr!=THERON_BOOT_BRIDGE_STEP) fprintf(stderr,"live segment stop %04x sp %02x\n",
                ph->cpu.pc,ph->cpu.sp);
            assert(rr==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<2000 && writer && stride && second_writer &&
            ph->cpu.sp==0xe6 && ph->bus.mpr[6]==0x6a && !probe->tia.active);
        assert(theron_v1_startup_bb09_owns(&ph->bus,&ph->cpu));
        /* Equal endpoints restore the saved Y before the descriptor loop. */
        uint8_t saved_y=ram[0x1e7];
        ram[0xae]=ram[0xb0]; steps=0;
        while(ph->cpu.pc!=0xbadbu && steps++<12u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<8 && ph->cpu.sp==0xe7 && ph->cpu.y==saved_y);
        assert(theron_v1_startup_bad9_owns(&ph->bus,&ph->cpu));
        /* Terminate the real inline list, execute its clocked copy and
         * advance the saved pointer using the live $6A frame. */
        assert(lub_w(&ph->bus,0x4aac,0xff));
        ph->cpu.y=1; /* First descriptor offset after LDY #$01. */
        steps=0;
        while(ph->cpu.pc!=0x59a5u && steps++<60u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<60 && ph->cpu.sp==0xe7 && ph->cpu.a==ph->cpu.y);
        uint8_t offset=ph->cpu.y, saved_lo=ram[0x1e8], saved_hi=ram[0x1e9];
        assert(theron_v1_startup_4e44_jump_owns(&ph->bus,&ph->cpu));
        ram[0x1f0]^=1;
        assert(!theron_v1_startup_4e44_jump_owns(&ph->bus,&ph->cpu));
        ram[0x1f0]^=1;
        steps=0;
        uint16_t target=(uint16_t)(0x4aabu+offset);
        while(ph->cpu.pc!=target && steps++<16u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
        }
        assert(steps<16 && ph->cpu.sp==0xe9 && ph->bus.mpr[6]==0x6a &&
            ram[1]==saved_lo && ram[2]==saved_hi && ram[3]==(uint8_t)target && ram[4]==0x4a);
        if(target==0x4ab1u) {
            probe->remaining=0;
            assert(theron_v1_native_boot_bridge_step(probe,1000)==THERON_BOOT_BRIDGE_STEP);
            assert(ph->cpu.pc==0x4628u && ph->cpu.sp==0xebu &&
                probe->startup_low_us_restore && probe->remaining);
        }
        }
        free(vdc); free(probe);
    }
    free(raw); free(cd); free(ram);
}
int main(void)
{
    const char *jp=getenv("FIRESTAFF_THERON_TRACK02_JP_RAW");
    const char *us=getenv("FIRESTAFF_THERON_TRACK02_RAW");
    if(!jp || !us) return 77;
    check_region(jp,THERON_TRACK02_MD5_JP_BIN,true,false);
    check_region(jp,THERON_TRACK02_MD5_JP_BIN,true,true);
    check_region(us,THERON_TRACK02_MD5_US_BIN,false,false);
    return 0;
}
