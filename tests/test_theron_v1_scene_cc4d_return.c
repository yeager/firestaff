#include "theron_v1_scene_cc4d_return.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneCc4dSource source;
    assert(theron_v1_scene_cc4d_read(track,(size_t)length,md5,&source));
    free(track);
    unsigned continued=0,done=0;
    for (unsigned pending=0;pending<256;++pending)
    for (unsigned cb=0;cb<4;++cb) for (unsigned queues=0;queues<4;++queues) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_CC4D);
        pad.input_28b8=0x9d;
        pad.zp_cb=(uint8_t)cb; pad.gate_2e06=(uint8_t)pending;
        sprites.gate_2922=255; sprites.x_low[0]=0x20; sprites.y_low[0]=0x40;
        TheronV1ScenePendingInput p={.zp_cb=(uint8_t)cb,
            .queue_a_2e02=(uint8_t)(queues&1),.count_a_2e03=255,
            .queue_b_2e04=(uint8_t)(queues&2),.count_b_2e05=255,
            .pending_2e06=(uint8_t)pending,.adjacent_2e07=0x51,
            .count_2922=255,.count_2923=255,.sprite_x_2e7a=0x20,.sprite_y_2e3a=0x40};
        TheronV1ScenePendingInput expected=p;
        TheronV1ScenePendingRoute r=theron_v1_scene_pending_input(&source.action,&expected);
        assert(r!=THERON_PENDING_INVALID);
        TheronV1SceneJoypadIrq ep=pad;
        TheronV1SceneSpriteIrq es=sprites;
        TheronV1SceneLiveIrq ei=irq;
        ei.pad=&ep; ei.sprites=&es;
        if (r==THERON_PENDING_RETURN) {
            ep.gate_2e06=expected.pending_2e06;
            es.gate_2922=expected.count_2922;
            es.x_low[0]=expected.sprite_x_2e7a;
            es.y_low[0]=expected.sprite_y_2e3a;
            assert(theron_v1_scene_live_irq_after_cc4d(&ei)==THERON_LIVE_IRQ_DONE);
        }
        TheronV1ScenePendingInput bad=p; bad.zp_cb^=1;
        assert(theron_v1_scene_cc4d_pending_return(&source,&irq,&bad)==THERON_CC4D_INVALID);
        assert(bad.zp_cb==(uint8_t)(p.zp_cb^1) && irq.pad==&pad);
        TheronV1SceneCc4dRoute result=theron_v1_scene_cc4d_pending_return(&source,&irq,&p);
        assert(!memcmp(&p,&expected,sizeof p) && !memcmp(&pad,&ep,sizeof pad) &&
            !memcmp(&sprites,&es,sizeof sprites));
        if (r==THERON_PENDING_CONTINUE_CC80) {
            ++continued;
            assert(result==THERON_CC4D_CONTINUE_CC80 && irq.pad==&pad &&
                irq.sprites==&sprites && irq.stage==ei.stage);
        } else {
            ++done;
            assert(result==THERON_CC4D_IRQ_DONE && !irq.stage && !irq.pad);
        }
    }
    assert(continued && done);
    printf("PASS: %s CC4D continuation=%u done=%u\n",kind,continued,done);
    return 0;
}
int main(void)
{
    static const struct { const char *kind,*env,*md5; } variants[]={
        {"jp-bin","FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"jp-iso","FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"us-bin","FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"us-iso","FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (unsigned i=0;i<4;++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        int result=run(variants[i].kind,path,variants[i].md5);
        if (result) return result;
        ran=true;
    }
    return ran?0:77;
}
