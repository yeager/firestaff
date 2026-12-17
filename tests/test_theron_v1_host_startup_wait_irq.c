#include "theron_v1_host_startup_wait_irq.h"
#include "theron_v1_scene_media_internal.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint8_t memory[65536];
    TheronV1VdcDisplayClock video;
    unsigned cycles, pending;
} Bus;
static uint8_t peek(void *ctx,uint16_t a) { return ((Bus *)ctx)->memory[a]; }
static void write_byte(void *ctx,uint16_t a,uint8_t v)
{
    ((Bus *)ctx)->memory[a]=v;
}
static void advance(void *ctx,unsigned n) { ((Bus *)ctx)->cycles+=n; }
static TheronV1CpuIrqSample last_cycle(void *ctx,uint8_t p)
{
    Bus *b=ctx;
    ++b->cycles;
    if (b->pending==2u) b->video.irq_asserted=true;
    return (TheronV1CpuIrqSample){.previous_p=p,.mask_delay=7,
        .pending=(uint16_t)b->pending};
}

static void check(const uint8_t *raw,size_t size,const char *md5,bool jp,
    unsigned irq)
{
    static Bus b;
    memset(&b,0,sizeof b);
    static Theron_V1_VdcDevice vdc;
    b.video.device=&vdc;
    TheronV1StartupSequenceSource source={0};
    assert(theron_v1_startup_sequence_read(raw,size,md5,&source));
    uint16_t base=jp ? 0x4526u : 0x452cu;
    size_t user=(jp?0x81800u:0x82000u)+(base&8191u);
    assert(scene_media_copy_user(raw,size,md5,user,b.memory+base,12));
    b.memory[0x28b7]=7;
    b.memory[0x21fe]=0x36; b.memory[0x21ff]=0xd6;
    /* The test owns the mapped vector. No System Card image is embedded. */
    b.memory[0xfff8]=0x70; b.memory[0xfff9]=0xe8;
    uint8_t mpr[8]={0xff,0xf8,0x68,0,0,0,0x6d,0};
    TheronV1SystemIrq1Cpu cpu={.core={.pc=base,.p=4,.sp=0xfd}};
    TheronV1StartupSequence state={.phase=4};
    TheronV1SceneClock clock={.timer_28b7=7};
    TheronV1SceneHostIrq host={0};
    TheronV1HostCpuIrqBus bus={&b,advance,peek,peek,write_byte,last_cycle};
    TheronV1SceneWaitHardware hw={&b,advance,last_cycle};
    uint16_t vector=0;
    for (unsigned i=0;i<3;i++) {
        TheronV1StartupTiming timing;
        assert(theron_v1_startup_sequence_step_timed(&source,&state,&cpu,mpr,
            &bus,&clock,&b.video,&host,&hw,&vector,&timing)==THERON_SEQUENCE_STEP);
        assert(timing.cpu_cycles && !timing.hardware_advanced);
        advance(&b,timing.cpu_cycles);
    }
    assert(cpu.core.pc==base+5u && cpu.core.sp==0xfc);
    unsigned before=b.cycles;
    TheronV1CpuIrqSample sample={0};
    TheronV1HostCpuIrqBus invalid=bus; invalid.last_cycle=NULL;
    assert(theron_v1_host_startup_wait_irq_step(&source,&state,&cpu,mpr,&invalid,
        &clock,&b.video,&host,&vector,&sample)==THERON_HOST_START_WAIT_INVALID);
    assert(b.cycles==before && cpu.core.pc==base+5u);
    assert(theron_v1_host_startup_wait_irq_step(&source,&state,&cpu,mpr,&bus,
        &clock,&b.video,&host,&vector,&sample)==THERON_HOST_START_WAIT_CONTINUE);
    assert(b.cycles==before+5u && cpu.core.pc==base+8u && !vector);
    b.pending=irq; before=b.cycles;
    TheronV1HostStartupWaitResult r=theron_v1_host_startup_wait_irq_step(
        &source,&state,&cpu,mpr,&bus,&clock,&b.video,&host,&vector,&sample);
    if (irq==2u) {
        assert(r==THERON_HOST_START_WAIT_IRQ_ENTERED && vector==0xfff8);
        assert(b.cycles==before+4u+8u && host.accepted==&b.video);
        assert(cpu.core.pc==0xe870 && cpu.core.sp==0xf9 && (cpu.core.p&4u));
        assert(b.memory[0x21fc]==(uint8_t)((base+5u) >> 8));
        assert(b.memory[0x21fb]==(uint8_t)(base+5u));
        assert(state.wait.next_pc==base+5u);
    } else {
        assert(r==THERON_HOST_START_WAIT_OTHER_IRQ && vector==0xfffa);
        assert(b.cycles==before+4u && !host.accepted);
        assert(cpu.core.pc==base+5u && cpu.core.sp==0xfc);
    }
}

static int run(const char *path,const char *md5,bool jp)
{
    if (!path) return 77;
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long n=ftell(f); assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)n); assert(raw && fread(raw,1,(size_t)n,f)==(size_t)n);
    fclose(f);
    check(raw,(size_t)n,md5,jp,2);
    check(raw,(size_t)n,md5,jp,4);
    free(raw); return 0;
}
int main(void)
{
    int jp=run(getenv("FIRESTAFF_THERON_TRACK02_JP_RAW"),THERON_TRACK02_MD5_JP_BIN,true);
    int us=run(getenv("FIRESTAFF_THERON_TRACK02_RAW"),THERON_TRACK02_MD5_US_BIN,false);
    if (jp==77 && us==77) return 77;
    puts("Startup wait IRQ handoff passed");
    return 0;
}
