#include "theron_v1_scene_vblank_wait.h"
#include "theron_v1_track02.h"
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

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
