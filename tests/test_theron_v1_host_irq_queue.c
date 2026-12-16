#include "theron_v1_host_irq_queue.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const TheronV1HostIrqQueueSource *source,unsigned held,
    unsigned mode,unsigned pending,bool equal,bool binary)
{
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
        0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    pad.mode_290d=(uint8_t)mode; pad.gate_2e06=(uint8_t)pending;
    pad.zp_c7=0x13; pad.zp_c9=0x14;
    sprites.x_low[0]=0x20; sprites.y_low[0]=0x10;
    TheronV1ScenePendingInput p={.pending_2e06=(uint8_t)pending};
    TheronV1SceneCc88Queue queue={.read_2908=(uint8_t)(equal?1:2),
        .write_2909=1,.base_00=0x68,.mpr3=0x51,
        .x_28fc={1,2,3,4},.y_2900={5,6,7,8},.value_2904={9,10,11,12}};
    TheronV1SceneClock ec=clock;
    TheronV1SceneJoypadIrq ep=pad;
    TheronV1SceneSpriteIrq es=sprites;
    TheronV1SceneLiveIrq ei=irq;
    ei.clock=&ec; ei.pad=&ep; ei.sprites=&es;
    TheronV1ScenePendingInput pp=p;
    TheronV1SceneCc88Queue eq=queue;
    TheronV1SceneCcbeEntry ee={0},entry={0};
    TheronV1SceneLiveIrqResult route=theron_v1_host_irq_sample_pad(&ei,(uint8_t)held);
    TheronV1HostIrqQueueRoute expected;
    if (route==THERON_LIVE_IRQ_DONE) expected=THERON_HOST_QUEUE_DONE;
    else if (route==THERON_LIVE_IRQ_RESET_E000) expected=THERON_HOST_QUEUE_RESET_E000;
    else if (route==THERON_LIVE_IRQ_CALL_D26B) expected=THERON_HOST_QUEUE_CALL_D26B;
    else {
        assert(route==THERON_LIVE_IRQ_CALL_CC4D);
        pp.zp_cb=ep.zp_cb; pp.pending_2e06=ep.gate_2e06;
        pp.count_2922=es.gate_2922;
        pp.sprite_x_2e7a=es.x_low[0]; pp.sprite_y_2e3a=es.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(&source->queue,
            &ei,&pp,&eq,0x71,binary,&ee);
        expected=qr==THERON_QUEUE_IRQ_DONE?THERON_HOST_QUEUE_DONE:
            qr==THERON_QUEUE_CONTINUE_CCBE?THERON_HOST_QUEUE_CONTINUE_CCBE:
            THERON_HOST_QUEUE_INVALID;
    }
    TheronV1SceneClock oldc=clock;
    TheronV1SceneJoypadIrq oldp=pad;
    TheronV1SceneSpriteIrq olds=sprites;
    TheronV1ScenePendingInput oldpending=p;
    TheronV1SceneCc88Queue oldq=queue;
    unsigned stage=irq.stage;
    TheronV1HostIrqQueueRoute result=theron_v1_host_irq_poll_queue(source,&irq,
        (uint8_t)held,&p,&queue,0x71,binary,&entry);
    assert(result==expected);
    if (result==THERON_HOST_QUEUE_INVALID) {
        assert(irq.stage==stage && irq.clock==&clock && irq.pad==&pad);
        assert(!memcmp(&clock,&oldc,sizeof clock) && !memcmp(&pad,&oldp,sizeof pad));
        assert(!memcmp(&sprites,&olds,sizeof sprites) && !memcmp(&p,&oldpending,sizeof p));
        assert(!memcmp(&queue,&oldq,sizeof queue));
    } else {
        assert(!memcmp(&clock,&ec,sizeof clock) && !memcmp(&pad,&ep,sizeof pad));
        assert(!memcmp(&sprites,&es,sizeof sprites) && !memcmp(&p,&pp,sizeof p));
        assert(!memcmp(&queue,&eq,sizeof queue) && irq.stage==ei.stage);
        if (irq.stage) assert(irq.clock==&clock && irq.pad==&pad && irq.sprites==&sprites);
        if (result==THERON_HOST_QUEUE_CONTINUE_CCBE)
            assert(entry.a==ee.a && entry.x==ee.x && entry.y==ee.y);
    }
}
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
    TheronV1HostIrqQueueSource source;
    assert(theron_v1_host_irq_queue_read(track,(size_t)length,md5,&source));
    free(track);
    for (unsigned held=0;held<256;++held) for (unsigned mode=0;mode<2;++mode)
    for (unsigned p=0;p<2;++p) for (unsigned eq=0;eq<2;++eq)
    for (unsigned binary=0;binary<2;++binary)
        check(&source,held,mode,p,eq!=0,binary!=0);
    printf("PASS: %s host IRQ queue\n",kind);
    return 0;
}
int main(void)
{
    static const struct { const char *env,*md5,*kind; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,"JP BIN"},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,"JP ISO"},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,"US BIN"},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,"US ISO"}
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
