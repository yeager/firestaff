#include "theron_v1_scene_direction_queue.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const TheronV1SceneDirectionQueueSource *source,unsigned held,
    unsigned pending,bool equal,bool binary)
{
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
        0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    pad.mode_290d=1;
    assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_D26B);
    pad.input_28b8=(uint8_t)held; pad.last_291d=0;
    pad.gate_2e06=(uint8_t)pending;
    TheronV1SceneInputDispatchState state={.sprite_y_2e3a=0x10};
    TheronV1SceneDirectionSprite sprite={.sprite_y_2e3a=0x10,
        .sprite_x_2e7a=0x20,.last_2911=0x71};
    TheronV1SceneDirectionSprite reset=sprite;
    assert(theron_v1_scene_direction_queue_begin(source,&reset));
    assert(!reset.last_2911 && reset.sprite_x_2e7a==sprite.sprite_x_2e7a);
    TheronV1ScenePendingInput p={.pending_2e06=(uint8_t)pending};
    TheronV1SceneCc88Queue queue={.read_2908=(uint8_t)(equal?1:2),
        .write_2909=1,.base_00=0x68,.mpr3=0x51,
        .x_28fc={1,2,3,4},.y_2900={5,6,7,8},.value_2904={9,10,11,12}};
    TheronV1SceneLiveIrq expected_irq=irq;
    TheronV1SceneJoypadIrq expected_pad=pad;
    TheronV1SceneSpriteIrq expected_sprites=sprites;
    expected_irq.pad=&expected_pad; expected_irq.sprites=&expected_sprites;
    TheronV1ScenePendingInput ep=p;
    TheronV1SceneCc88Queue eq=queue;
    TheronV1SceneCcbeEntry ee={0},entry={0};
    TheronV1SceneLiveIrqResult route=theron_v1_scene_direction_return_irq(
        &source->direction,&expected_irq,&state,&sprite);
    TheronV1SceneDirectionQueueRoute expected=THERON_DIRECTION_QUEUE_IRQ_DONE;
    if (route==THERON_LIVE_IRQ_CALL_CC4D) {
        ep.zp_cb=expected_pad.zp_cb; ep.pending_2e06=expected_pad.gate_2e06;
        ep.count_2922=expected_sprites.gate_2922;
        ep.sprite_x_2e7a=expected_sprites.x_low[0];
        ep.sprite_y_2e3a=expected_sprites.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(&source->queue,
            &expected_irq,&ep,&eq,sprite.last_2911,binary,&ee);
        expected=qr==THERON_QUEUE_IRQ_DONE?THERON_DIRECTION_QUEUE_IRQ_DONE:
            qr==THERON_QUEUE_CONTINUE_CCBE?THERON_DIRECTION_QUEUE_CONTINUE_CCBE:
            THERON_DIRECTION_QUEUE_INVALID;
    } else assert(route==THERON_LIVE_IRQ_DONE);
    TheronV1SceneJoypadIrq old_pad=pad;
    TheronV1SceneSpriteIrq old_sprites=sprites;
    TheronV1ScenePendingInput old_p=p;
    TheronV1SceneCc88Queue old_q=queue;
    unsigned old_stage=irq.stage;
    TheronV1SceneDirectionQueueRoute result=theron_v1_scene_direction_queue_return(
        source,&irq,&state,&sprite,&p,&queue,binary,&entry);
    assert(result==expected);
    if (result==THERON_DIRECTION_QUEUE_INVALID) {
        assert(irq.stage==old_stage && irq.pad==&pad);
        assert(!memcmp(&pad,&old_pad,sizeof pad) && !memcmp(&sprites,&old_sprites,sizeof sprites));
        assert(!memcmp(&p,&old_p,sizeof p) && !memcmp(&queue,&old_q,sizeof queue));
    } else {
        assert(!memcmp(&pad,&expected_pad,sizeof pad) &&
            !memcmp(&sprites,&expected_sprites,sizeof sprites));
        assert(!memcmp(&p,&ep,sizeof p) && !memcmp(&queue,&eq,sizeof queue));
        if (result==THERON_DIRECTION_QUEUE_CONTINUE_CCBE) {
            assert(irq.pad==&pad && irq.sprites==&sprites && irq.stage==expected_irq.stage);
            assert(entry.a==ee.a && entry.x==ee.x && entry.y==ee.y);
        } else assert(!irq.stage);
    }
    if (held==1 && !pending && !equal && binary) assert(queue.value_2904[1]==0x71);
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
    TheronV1SceneDirectionQueueSource source;
    assert(theron_v1_scene_direction_queue_read(track,(size_t)length,md5,&source));
    free(track);
    for (unsigned held=0;held<256;++held) for (unsigned p=0;p<2;++p)
    for (unsigned eq=0;eq<2;++eq) for (unsigned binary=0;binary<2;++binary)
        check(&source,held,p,eq!=0,binary!=0);
    printf("PASS: %s direction queue return\n",kind);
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
