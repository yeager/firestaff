#include "theron_v1_scene_input_action.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_scene_live_irq_source.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneInputActionSource source,old;
    assert(theron_v1_scene_input_action_source_read(raw,(size_t)len,md5,&source));
    assert(source.ready && source.jp==jp);
    /* Compose the held input, source IRQ and the bounded input handlers.
     * The remaining movement and queue calls stay outside this test. */
    TheronV1SceneClock clock = {0};
    Theron_V1_CddaSequence sequence = {1, 2, 1};
    TheronV1SceneSpriteIrq sprites = {0};
    TheronV1SceneJoypadIrq pad = {0};
    TheronV1SceneLiveIrq irq = {0};
    pad.gate_2e06 = 1;
    assert(theron_v1_scene_live_irq_begin(&irq, &clock, &sequence, &sprites,
        &pad, 0, 1, NULL) == THERON_LIVE_IRQ_POLL_PAD);
    TheronV1PadReads reads = theron_v1_host_pad_reads(THERON_PAD_UP);
    assert(theron_v1_scene_live_irq_pad(&irq, reads.first, reads.second) ==
        THERON_LIVE_IRQ_CALL_D26B);
    TheronV1SceneDirectionGate gate = {0};
    gate.input_28b8 = pad.input_28b8;
    assert(theron_v1_scene_direction_gate(&source, &gate) == THERON_DIRECTION_CONTINUE);
    assert(gate.last_directions_2912 == THERON_PAD_UP);
    assert(theron_v1_scene_live_irq_after_d26b(&irq) == THERON_LIVE_IRQ_CALL_CC4D);
    TheronV1ScenePendingInput pending = {0};
    pending.pending_2e06 = 1;
    pending.queue_a_2e02 = 1;
    assert(theron_v1_scene_pending_input(&source, &pending) == THERON_PENDING_RETURN);
    assert(pending.count_a_2e03 == 1 && !pending.pending_2e06);
    assert(theron_v1_scene_live_irq_after_cc4d(&irq) == THERON_LIVE_IRQ_DONE);
    assert(clock.timer_28b7 == 1);
    old=source;
    assert(!theron_v1_scene_input_action_source_read(raw,(size_t)len,"invalid",&source));
    assert(source.ready==old.ready && source.jp==old.jp);
    free(raw);
    for (unsigned input=0;input<256u;++input)
        for (unsigned last=0;last<16u;++last)
            for (unsigned repeat=0;repeat<256u;++repeat) {
                TheronV1SceneDirectionGate s={(uint8_t)input,(uint8_t)(last<<4u),
                    (uint8_t)repeat,0x71,0x42,0x17,0x24},expected=s;
                TheronV1SceneDirectionRoute route=THERON_DIRECTION_OTHER_INPUT;
                if (!(input&15u)) {
                    bool allow=true;
                    if ((input&0xf0u)==(last<<4u)) {
                        expected.repeat_2920=(uint8_t)(repeat+1u);
                        allow=expected.repeat_2920>=12u;
                    }
                    if (allow) {
                        route=THERON_DIRECTION_CONTINUE;
                        expected.repeat_2920=0;
                        expected.last_directions_2912=input&0xf0u;
                        expected.saved_290f=0x71; expected.saved_2910=0x42;
                    }
                }
                assert(theron_v1_scene_direction_gate(&source,&s)==route);
                assert(!memcmp(&s,&expected,sizeof s));
            }
    for (unsigned pending=0;pending<2u;++pending)
        for (unsigned cb=0;cb<2u;++cb)
            for (unsigned a=0;a<2u;++a)
                for (unsigned b=0;b<2u;++b) {
                    TheronV1ScenePendingInput s={(uint8_t)cb,(uint8_t)a,255,
                        (uint8_t)b,255,(uint8_t)pending,0x42,255,255,0x11,0x22},e=s;
                    TheronV1ScenePendingRoute route=THERON_PENDING_RETURN;
                    if (!pending) route=THERON_PENDING_CONTINUE_CC80;
                    else if (!cb && (a || b)) {
                        if (a) e.count_a_2e03=0; else e.count_b_2e05=0;
                        e.count_2922=e.count_2923=0;
                        e.sprite_x_2e7a=1; e.sprite_y_2e3a=0x42; e.pending_2e06=0;
                    }
                    assert(theron_v1_scene_pending_input(&source,&s)==route);
                    assert(!memcmp(&s,&e,sizeof s));
                }
    assert(theron_v1_scene_direction_gate(NULL,NULL)==THERON_DIRECTION_INVALID);
    assert(theron_v1_scene_pending_input(NULL,NULL)==THERON_PENDING_INVALID);
}

int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    check(argv[1],argv[2],true); check(argv[3],argv[4],true);
    check(argv[5],argv[6],false); check(argv[7],argv[8],false);
    puts("PASS: authentic regional input action windows and bounded branches");
    return 0;
}
