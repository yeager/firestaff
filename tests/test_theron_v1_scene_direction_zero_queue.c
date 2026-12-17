#include "theron_v1_scene_direction_queue.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error Assertions required
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const TheronV1SceneDirectionQueueSource *src,unsigned held,
    unsigned phase,unsigned step,bool binary)
{
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
        0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    sprites.x_low[0]=0x51; sprites.y_low[0]=0x76; sprites.flags[0]=1;
    sprites.partial_2927=0xff;
    pad.byte_2920=phase; pad.byte_2921=step;
    TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)(held<<4));
    assert(theron_v1_scene_live_irq_pad(&irq,reads.first,reads.second)==
        THERON_LIVE_IRQ_CALL_D26B);
    TheronV1SceneDirectionZeroState state={.tmp_291e=0xfe,.tmp_291f=0x9f,
        .x_hi_2e7b=0x83}, expected=state;
    expected.input_28b8=pad.input_28b8;
    expected.phase_2920=pad.byte_2920; expected.step_2921=pad.byte_2921;
    expected.partial_2927=sprites.partial_2927;
    expected.x_2e7a=sprites.x_low[0]; expected.y_2e3a=sprites.y_low[0];
    expected.flags_2eba=sprites.flags[0];
    TheronV1SceneDirectionZeroRoute want=theron_v1_scene_direction_zero_begin(
        &src->zero,&expected,false);
    TheronV1SceneDirectionZeroContinuation call={0};
    TheronV1SceneDirectionZeroState before=state;
    assert(theron_v1_scene_direction_queue_zero_begin(src,&irq,&state,&call,true)==
        THERON_DIRECTION_ZERO_INVALID);
    assert(!memcmp(&state,&before,sizeof state) && !call.stage && !call.irq);
    uint8_t mpr[8]={0xff,0xf8,0x68,0x72,0x79,0x70,0x6b,0};
    uint8_t old_mpr[8]; memcpy(old_mpr,mpr,sizeof mpr);
    assert(theron_v1_scene_direction_queue_d26b_zero_begin(src,&irq,&state,&call,
        0x67,mpr,false)==THERON_DIRECTION_ZERO_INVALID);
    assert(!memcmp(mpr,old_mpr,sizeof mpr) && !memcmp(&state,&before,sizeof state));
    for (unsigned slot=1;slot<=6;slot++) {
        if (slot!=1 && slot!=2 && slot!=6) continue;
        mpr[slot]^=1;
        assert(theron_v1_scene_direction_queue_d26b_zero_begin(src,&irq,&state,&call,
            0x68,mpr,false)==THERON_DIRECTION_ZERO_INVALID);
        mpr[slot]^=1;
    }
    assert(theron_v1_scene_direction_queue_d26b_zero_begin(src,&irq,&state,&call,
        0x68,mpr,true)==THERON_DIRECTION_ZERO_INVALID);
    assert(theron_v1_scene_direction_queue_d26b_zero_begin(src,&irq,&state,&call,
        0x68,mpr,false)==want);
    old_mpr[3]=0x6b;
    assert(!memcmp(mpr,old_mpr,sizeof mpr));
    assert(!memcmp(&state,&expected,sizeof state));
    assert(pad.byte_2920==state.phase_2920 && pad.byte_2921==state.step_2921);
    assert(sprites.x_low[0]==state.x_2e7a && sprites.y_low[0]==state.y_2e3a &&
        sprites.flags[0]==state.flags_2eba);
    assert(theron_v1_scene_direction_queue_zero_begin(src,&irq,&state,&call,false)==
        THERON_DIRECTION_ZERO_INVALID);
    /* A caller-owned display continuation can change live sprite state. */
    if (want==THERON_DIRECTION_ZERO_CALL_D5C1) {
        sprites.x_low[0]^=0x11; sprites.y_low[0]^=0x22;
    }
    TheronV1SceneJoypadIrq ep=pad;
    TheronV1SceneSpriteIrq es=sprites;
    TheronV1SceneLiveIrq ei=irq;
    ei.pad=&ep; ei.sprites=&es;
    if (want==THERON_DIRECTION_ZERO_CALL_D5C1) ++es.partial_2927;
    TheronV1ScenePendingInput p={0},pp=p;
    TheronV1SceneCc88Queue q={.read_2908=0,.write_2909=1,.base_00=0x68},eq=q;
    TheronV1SceneCcbeEntry e={0},ee={0};
    TheronV1SceneLiveIrqResult route=theron_v1_scene_live_irq_after_d26b(&ei);
    TheronV1SceneDirectionQueueRoute result=THERON_DIRECTION_QUEUE_IRQ_DONE;
    if (route==THERON_LIVE_IRQ_CALL_CC4D) {
        pp.zp_cb=ep.zp_cb; pp.pending_2e06=ep.gate_2e06;
        pp.count_2922=es.gate_2922;
        pp.sprite_x_2e7a=es.x_low[0]; pp.sprite_y_2e3a=es.y_low[0];
        TheronV1SceneQueueRoute qr=theron_v1_scene_queue_dispatch(&src->queue,
            &ei,&pp,&eq,state.last_2911,binary,&ee);
        result=qr==THERON_QUEUE_IRQ_DONE?THERON_DIRECTION_QUEUE_IRQ_DONE:
            qr==THERON_QUEUE_CONTINUE_CCBE?THERON_DIRECTION_QUEUE_CONTINUE_CCBE:
            THERON_DIRECTION_QUEUE_INVALID;
    } else assert(route==THERON_LIVE_IRQ_DONE);
    TheronV1SceneJoypadIrq oldp=pad;
    TheronV1SceneSpriteIrq olds=sprites;
    unsigned old_stage=irq.stage;
    TheronV1SceneDirectionQueueRoute got=theron_v1_scene_direction_queue_zero_finish(
        src,&irq,&state,&call,&p,&q,binary,&e);
    assert(got==result);
    if (got==THERON_DIRECTION_QUEUE_INVALID) {
        assert(irq.stage==old_stage && call.irq==&irq);
        assert(!memcmp(&pad,&oldp,sizeof pad) && !memcmp(&sprites,&olds,sizeof sprites));
    } else {
        assert(!memcmp(&pad,&ep,sizeof pad) && !memcmp(&sprites,&es,sizeof sprites));
        assert(!memcmp(&p,&pp,sizeof p) && !memcmp(&q,&eq,sizeof q));
        assert(irq.stage==ei.stage && !call.stage && !call.irq);
        if (got==THERON_DIRECTION_QUEUE_CONTINUE_CCBE)
            assert(e.a==ee.a && e.x==ee.x && e.y==ee.y);
        assert(theron_v1_scene_direction_queue_zero_finish(src,&irq,&state,&call,
            &p,&q,binary,&e)==THERON_DIRECTION_QUEUE_INVALID);
    }
}
static int run(const char *kind,const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); if (!f) return 77;
    assert(!fseek(f,0,SEEK_END)); long n=ftell(f);
    assert(n>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)n);
    assert(track && fread(track,1,(size_t)n,f)==(size_t)n); fclose(f);
    TheronV1SceneDirectionQueueSource source;
    assert(theron_v1_scene_direction_queue_read(track,(size_t)n,md5,&source));
    free(track);
    for (unsigned held=0;held<16;held++) for (unsigned phase=0;phase<32;phase+=8)
    for (unsigned step=0;step<9;step++) for (unsigned binary=0;binary<2;binary++)
        check(&source,held,phase,step,binary!=0);
    printf("PASS: %s mode-zero queue\n",kind);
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
    for (unsigned i=0;i<4;i++) {
        const char *path=getenv(variants[i].env); if (!path) continue;
        int ret=run(variants[i].kind,path,variants[i].md5);
        if (ret) return ret;
        ran=true;
    }
    return ran?0:77;
}
