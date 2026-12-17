#include "theron_v1_scene_vblank_wait.h"
#include "theron_v1_host_cpu_irq.h"
#include "theron_v1_track02.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    unsigned cycles,edge;
    TheronV1VdcDisplayClock *video;
    uint8_t memory[65536];
} StepHardware;

static void step_advance(void *context,unsigned cycles)
{
    StepHardware *h=context;
    while (cycles--) {
        ++h->cycles;
        if (h->cycles==h->edge) {
            /* Test event at a controlled boundary, not a hardware timing
             * claim. Exercise the live scan/status/IRQ transitions. */
            assert(theron_v1_vdc_display_line_end(h->video,0)>=0);
            int event=theron_v1_vdc_display_line_begin(h->video);
            assert(event & THERON_V1_SCAN_VBLANK);
            assert(theron_v1_vdc_display_vblank_sample(h->video));
            assert(theron_v1_vdc_display_vblank_commit(h->video));
        }
    }
}

static uint8_t step_read(void *context,uint16_t address)
{ return ((StepHardware *)context)->memory[address]; }
static void step_write(void *context,uint16_t address,uint8_t value)
{ ((StepHardware *)context)->memory[address]=value; }

static TheronV1CpuIrqSample step_last(void *context,uint8_t p)
{
    StepHardware *h=context;
    TheronV1CpuIrqSample sample={.previous_p=p,.mask_delay=3,
        .pending=h->video->irq_asserted?2u:0u};
    step_advance(context,1);
    return sample;
}

static void check_steps(const TheronV1SceneVblankWaitSource *src)
{
    for (unsigned edge=4;edge<=6;edge++) {
        Theron_V1_VdcDevice device;
        theron_v1_vdc_device_init(&device);
        device.ports.registers[5]=8;
        TheronV1VdcDisplayClock video={0};
        assert(theron_v1_vdc_display_frame_begin(&video,&device));
        assert(theron_v1_vdc_display_line_begin(&video)>=0);
        video.scan.display_counter=0;
        video.scan.vblank_counter=1;
        video.scan.display_wrap=2;
        TheronV1SceneClock clock={.timer_28b7=7};
        TheronV1SceneVblankWait wait={0};
        bool enabled=false;
        assert(theron_v1_scene_vblank_wait_enter(src,&wait,&enabled)==THERON_VBLANK_WAIT_SAMPLE);
        assert(theron_v1_scene_vblank_wait_sample(src,&wait,&clock)==THERON_VBLANK_WAIT_PENDING);
        TheronV1SceneWaitCpu cpu={.pc=src->jp?0x452b:0x4531,.a=7};
        TheronV1SceneHostIrq host={0};
        StepHardware context={.edge=edge,.video=&video};
        TheronV1SceneWaitHardware hw={&context,step_advance,step_last};
        uint16_t vector=0;
        if (edge==4) {
            TheronV1HostCpuIrq live={.pc=cpu.pc,.sp=0xff};
            TheronV1HostCpuIrqBus bus={&context,step_advance,step_read,
                step_read,step_write,step_last};
            TheronV1CpuIrqSample sample={0};
            context.memory[0xfff8]=0x70; context.memory[0xfff9]=0xe8;
            context.memory[0xe870]=0x40;
            assert(theron_v1_host_cpu_wait_step(src,&wait,&clock,&video,&host,
                &live,&bus,&vector,&sample)==THERON_HOST_WAIT_IRQ_ENTERED);
            assert(context.cycles==13 && vector==0xfff8 && live.pc==0xe870 &&
                live.sp==0xfc && host.accepted==&video);
            assert(context.memory[0x21ff]==(uint8_t)(cpu.pc>>8) &&
                context.memory[0x21fe]==(uint8_t)(cpu.pc+3) &&
                (context.memory[0x21fd]&0x83u)==3u);
            assert(theron_v1_host_cpu_rti(&live,&bus,&sample));
            assert(context.cycles==20 && live.pc==(uint16_t)(cpu.pc+3) &&
                live.sp==0xff && (live.p&0x83u)==3u);
            continue;
        }
        TheronV1SceneWaitStep result=theron_v1_scene_vblank_wait_step(
            src,&wait,&clock,&video,&host,&cpu,&hw,&vector);
        assert(context.cycles==5 && cpu.pc==(src->jp?0x452e:0x4534));
        assert((cpu.p&0x83u)==3u);
        if (edge==4) {
            assert(result==THERON_WAIT_STEP_VDC_IRQ && vector==0xfff8 && host.accepted==&video);
        } else {
            assert(result==THERON_WAIT_STEP_CONTINUE && !vector && !host.accepted);
            result=theron_v1_scene_vblank_wait_step(src,&wait,&clock,&video,&host,&cpu,&hw,&vector);
            assert(context.cycles==9 && cpu.pc==(src->jp?0x452b:0x4531));
            assert(result==THERON_WAIT_STEP_VDC_IRQ && vector==0xfff8 && host.accepted==&video);
        }
    }
    Theron_V1_VdcDevice device;
    theron_v1_vdc_device_init(&device);
    TheronV1VdcDisplayClock video={.device=&device};
    TheronV1SceneClock clock={.timer_28b7=9};
    TheronV1SceneVblankWait wait={0};
    bool enabled=false;
    assert(theron_v1_scene_vblank_wait_enter(src,&wait,&enabled)==THERON_VBLANK_WAIT_SAMPLE);
    assert(theron_v1_scene_vblank_wait_sample(src,&wait,&clock)==THERON_VBLANK_WAIT_PENDING);
    clock.timer_28b7=10;
    TheronV1SceneWaitCpu cpu={.pc=src->jp?0x452b:0x4531,.a=9};
    TheronV1SceneHostIrq host={0};
    StepHardware context={.edge=100,.video=&video};
    TheronV1SceneWaitHardware hw={&context,step_advance,step_last};
    uint16_t vector=0;
    assert(theron_v1_scene_vblank_wait_step(src,&wait,&clock,&video,&host,&cpu,&hw,&vector)==THERON_WAIT_STEP_CONTINUE);
    assert(context.cycles==5 && wait.last==10 && (cpu.p&0x83u)==0x80u);
    assert(theron_v1_scene_vblank_wait_step(src,&wait,&clock,&video,&host,&cpu,&hw,&vector)==THERON_WAIT_STEP_PLP);
    assert(context.cycles==7 && cpu.pc==(src->jp?0x4530:0x4536));
    assert(theron_v1_scene_vblank_wait_step(src,&wait,&clock,&video,&host,&cpu,&hw,&vector)==THERON_WAIT_STEP_INVALID);
    assert(context.cycles==7);
}

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneVblankWaitSource src={0};
    assert(theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    assert(!theron_v1_scene_vblank_wait_source_read(raw,(size_t)len,"invalid",&src));
    free(raw);
    check_steps(&src);
    for (unsigned t=0;t<256u;++t)
        for (unsigned enabled=0;enabled<2u;++enabled) {
            TheronV1SceneClock clock={.timer_28b7=(uint8_t)t};
            Theron_V1_CddaSequence sequence={0};
            TheronV1SceneVblankWait wait={0};
            bool irq_enabled=enabled!=0;
            assert(theron_v1_scene_vblank_wait_enter(&src,&wait,&irq_enabled)==THERON_VBLANK_WAIT_SAMPLE);
            assert(irq_enabled);
            /* An IRQ can finish between CLI and the first LDA. */
            assert(theron_v1_scene_clock_irq_begin(&clock,&sequence,0));
            assert(theron_v1_scene_clock_irq_route(&clock,1)==THERON_V1_CDDA_IRQ_BUSY);
            assert(theron_v1_scene_clock_irq_finish(&clock));
            assert(theron_v1_scene_vblank_wait_sample(&src,&wait,&clock)==THERON_VBLANK_WAIT_PENDING);
            assert(wait.first==(uint8_t)(t+1u));
            Theron_V1_VdcDevice device={0};
            TheronV1VdcDisplayClock video={.device=&device,
                .scan={.active=true,.line_started=true}};
            TheronV1SceneWaitCpu horizon_cpu={.pc=jp?0x452b:0x4531,
                .a=wait.first,.p=0x40};
            for (unsigned phase=0;phase<1365u;phase++)
                for (size_t deadline=0;deadline<24u;deadline++) {
                    TheronV1SceneWaitCpu c=horizon_cpu;
                    TheronV1SceneWaitHorizon h={.master_phase=phase,
                        .other_event_cycles=deadline,.high_speed=true,.valid=true};
                    size_t limit=(1364u-phase)/3u;
                    if (!deadline) limit=0;
                    else if (limit>=deadline) limit=deadline-1u;
                    size_t expected=limit-limit%9u;
                    size_t used=theron_v1_scene_vblank_wait_advance(
                        &src,&wait,&clock,&video,&c,&h);
                    assert(used==expected && h.master_phase==phase+3u*used &&
                           h.other_event_cycles==deadline-used);
                    assert(c.pc==horizon_cpu.pc && c.a==horizon_cpu.a && c.p==(used?0x43:0x40));
                }
            TheronV1SceneWaitHorizon h={.other_event_cycles=100,
                .high_speed=true,.valid=true};
            TheronV1SceneWaitCpu c=horizon_cpu;
            video.irq_asserted=true;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            video.irq_asserted=false; video.status=0x20;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            video.status=0; video.vblank_phase=1;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            video.vblank_phase=0; device.dma.running=true;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            device.dma.running=false; device.dma.irq_pending=true;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            device.dma.irq_pending=false; device.sat_dma.irq_pending=true;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            device.sat_dma.irq_pending=false; h.cpu_pending=1;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            h.cpu_pending=0; h.sampled_irq=true;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            h.sampled_irq=false; h.high_speed=false;
            assert(!theron_v1_scene_vblank_wait_advance(&src,&wait,&clock,&video,&c,&h));
            assert(h.master_phase==0 && h.other_event_cycles==100 && c.p==horizon_cpu.p);

            TheronV1SceneWaitCpu cpu={.pc=jp?0x452b:0x4531,
                .a=wait.first,.p=0xc9};
            for (size_t budget=0;budget<36;budget++) {
                TheronV1SceneWaitCpu trial=cpu;
                size_t used=theron_v1_scene_vblank_wait_skip_equal(
                    &src,&wait,&clock,&trial,budget);
                assert(used==budget-budget%9u);
                assert(trial.pc==cpu.pc && trial.a==cpu.a);
                assert(trial.p==(used?0x4bu:0xc9u));
            }
            TheronV1SceneWaitCpu trial=cpu;
            trial.p|=4u;
            assert(!theron_v1_scene_vblank_wait_skip_equal(&src,&wait,&clock,&trial,9));
            trial=cpu; trial.p|=0x20u;
            assert(!theron_v1_scene_vblank_wait_skip_equal(&src,&wait,&clock,&trial,9));
            trial=cpu; trial.a++;
            assert(!theron_v1_scene_vblank_wait_skip_equal(&src,&wait,&clock,&trial,9));
            trial=cpu; trial.pc++;
            assert(!theron_v1_scene_vblank_wait_skip_equal(&src,&wait,&clock,&trial,9));
            trial=cpu; clock.timer_28b7++;
            assert(!theron_v1_scene_vblank_wait_skip_equal(&src,&wait,&clock,&trial,9));
            clock.timer_28b7--;

            assert(theron_v1_scene_vblank_wait_poll(&src,&wait,&clock,&irq_enabled)==THERON_VBLANK_WAIT_PENDING);
            assert(!theron_v1_scene_clock_irq_begin(&clock,&sequence,4));
            assert(theron_v1_scene_vblank_wait_poll(&src,&wait,&clock,&irq_enabled)==THERON_VBLANK_WAIT_PENDING);
            assert(theron_v1_scene_clock_irq_begin(&clock,&sequence,0));
            assert(theron_v1_scene_clock_irq_route(&clock,1)==THERON_V1_CDDA_IRQ_BUSY);
            assert(theron_v1_scene_vblank_wait_poll(&src,&wait,&clock,&irq_enabled)==THERON_VBLANK_WAIT_INVALID);
            assert(theron_v1_scene_clock_irq_finish(&clock));
            assert(theron_v1_scene_vblank_wait_poll(&src,&wait,&clock,&irq_enabled)==THERON_VBLANK_WAIT_DONE);
            assert(irq_enabled==(enabled!=0) && wait.last==(uint8_t)(t+2u));
            assert(theron_v1_scene_vblank_wait_enter(&src,&wait,&irq_enabled)==THERON_VBLANK_WAIT_SAMPLE);
        }
}
int main(int argc,char **argv)
{
    if (argc != 3) return 77;
    bool jp = !strcmp(argv[2], THERON_TRACK02_MD5_JP_BIN) ||
              !strcmp(argv[2], THERON_TRACK02_MD5_JP_ISO);
    check(argv[1], argv[2], jp);
    puts("PASS: authenticated regional VBlank wait and timer boundaries");
    return 0;
}
