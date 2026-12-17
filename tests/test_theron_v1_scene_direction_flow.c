#include "theron_v1_scene_direction_flow.h"
#include "theron_v1_host_pad_adapter.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    TheronV1SceneClock clock;
    Theron_V1_CddaSequence sequence;
    TheronV1SceneSpriteIrq sprites;
    TheronV1SceneJoypadIrq pad;
    TheronV1SceneLiveIrq irq;
    TheronV1SceneDirectionFlowState state;
    uint8_t mpr[8],page[8192],count;
} Case;

static void setup(Case *c,unsigned held,uint8_t x,uint8_t y,unsigned pending)
{
    memset(c,0,sizeof *c);
    assert(theron_v1_scene_live_irq_begin(&c->irq,&c->clock,&c->sequence,
        &c->sprites,&c->pad,0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    c->sprites.x_low[0]=x; c->sprites.y_low[0]=y;
    c->state.sub312.queue_a_2e02=(uint8_t)pending;
    c->state.queue.write_2909=1; c->state.queue.base_00=0x68;
    uint8_t mpr[]={0xff,0xf8,0x68,0,0,0,0x6b,0};
    memcpy(c->mpr,mpr,sizeof mpr);
    TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)(held<<4));
    assert(theron_v1_scene_live_irq_pad(&c->irq,reads.first,reads.second)==
        THERON_LIVE_IRQ_CALL_D26B);
}

static TheronV1SceneDirectionFlowRoute manual(
    const TheronV1SceneDirectionFlowSource *src,Case *c,unsigned *calls)
{
    TheronV1SceneDirectionZeroContinuation zero={0};
    TheronV1SceneDirectionZeroRoute z=theron_v1_scene_direction_queue_d26b_zero_begin(
        &src->queue,&c->irq,&c->state.zero,&zero,0x68,c->mpr,false);
    assert(z!=THERON_DIRECTION_ZERO_INVALID);
    if (z==THERON_DIRECTION_ZERO_CALL_D5C1) {
        TheronV1SceneDirectionDisplayContinuation display={0};
        TheronV1SceneDirectionDisplayRoute d=theron_v1_scene_direction_display_begin(
            &src->display,&c->irq,&c->state.zero,&zero,&display);
        unsigned steps=0;
        while (d==THERON_DIRECTION_DISPLAY_CALL_D2F9) {
            assert(++steps<=2);
            TheronV1SceneDirectionRefresh refresh={0};
            TheronV1SceneDirectionSub312Continuation sub={0};
            assert(theron_v1_scene_direction_refresh_begin(&src->display,&c->irq,
                &display,&refresh));
            TheronV1SceneDirectionSub312Route r=theron_v1_scene_direction_sub312_begin(
                &src->sub312,&c->irq,&c->state.sub312,&sub);
            if (r==THERON_SUB312_CALL_D4EC) {
                /* External D4EC and the selected D353/D3BC path return
                 * without modifying the controlled live shadows. */
                ++*calls;
                r=theron_v1_scene_direction_sub312_resume(&src->sub312,&c->irq,
                    &c->state.sub312,&sub);
                assert(r==THERON_SUB312_CONTINUE_D353 || r==THERON_SUB312_CONTINUE_D3BC);
                ++*calls;
            } else assert(r==THERON_SUB312_RETURN);
            assert(theron_v1_scene_direction_refresh_finish(&src->display,&c->irq,
                &display,&refresh,c->page,sizeof c->page,&c->count));
            d=theron_v1_scene_direction_display_resume(&src->display,&c->irq,
                &c->state.zero,&zero,&display);
        }
        assert(d==THERON_DIRECTION_DISPLAY_DONE);
    }
    TheronV1SceneDirectionQueueRoute q=theron_v1_scene_direction_queue_zero_finish(
        &src->queue,&c->irq,&c->state.zero,&zero,&c->state.pending,
        &c->state.queue,true,&c->state.entry);
    assert(q!=THERON_DIRECTION_QUEUE_INVALID);
    return q==THERON_DIRECTION_QUEUE_CONTINUE_CCBE ?
        THERON_DIRECTION_FLOW_CONTINUE_CCBE:THERON_DIRECTION_FLOW_DONE;
}

static void check(const TheronV1SceneDirectionFlowSource *src,unsigned held,
    uint8_t x,uint8_t y,unsigned pending)
{
    Case a,b;
    setup(&a,held,x,y,pending); setup(&b,held,x,y,pending);
    unsigned expected_calls=0,calls=0;
    TheronV1SceneDirectionFlowRoute expected=manual(src,&a,&expected_calls);
    TheronV1SceneDirectionFlow flow={0};
    TheronV1SceneDirectionFlowRoute r=theron_v1_scene_direction_flow_begin(src,
        &b.irq,&b.state,&flow,0x68,b.mpr,false,true,b.page,sizeof b.page,&b.count);
    unsigned steps=0;
    while (r==THERON_DIRECTION_FLOW_CALL_D4EC) {
        assert(++steps<=2); ++calls;
        assert(theron_v1_scene_direction_flow_after_d4ec(src,&b.irq,&a.state,&flow)==
            THERON_DIRECTION_FLOW_INVALID);
        r=theron_v1_scene_direction_flow_after_d4ec(src,&b.irq,&b.state,&flow);
        assert(r==THERON_DIRECTION_FLOW_CONTINUE_D353 || r==THERON_DIRECTION_FLOW_CONTINUE_D3BC);
        ++calls;
        assert(theron_v1_scene_direction_flow_after_d312(src,&b.irq,&b.state,&flow,
            false,b.page,sizeof b.page,&b.count)==THERON_DIRECTION_FLOW_INVALID);
        r=theron_v1_scene_direction_flow_after_d312(src,&b.irq,&b.state,&flow,
            true,b.page,sizeof b.page,&b.count);
    }
    assert(r==expected && calls==expected_calls);
    assert(!flow.stage && !flow.irq && !flow.state && !flow.source);
    assert(!memcmp(&a.state,&b.state,sizeof a.state));
    assert(!memcmp(&a.pad,&b.pad,sizeof a.pad));
    assert(!memcmp(&a.sprites,&b.sprites,sizeof a.sprites));
    assert(!memcmp(a.mpr,b.mpr,sizeof a.mpr) && a.count==b.count);
    assert(a.irq.stage==b.irq.stage);
}

int main(int argc,char **argv)
{
    if (argc!=3) return 77;
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneDirectionFlowSource src={0};
    assert(theron_v1_scene_direction_flow_read(raw,(size_t)len,argv[2],&src));
    free(raw);
    const uint8_t xs[]={0,0x51,0xff},ys[]={0,0xde,0xff};
    for (unsigned held=0;held<16;++held) for (unsigned x=0;x<3;++x)
    for (unsigned y=0;y<3;++y) for (unsigned p=0;p<2;++p)
        check(&src,held,xs[x],ys[y],p);
    puts("PASS: directional continuation flow");
    return 0;
}
