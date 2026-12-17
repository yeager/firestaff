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
