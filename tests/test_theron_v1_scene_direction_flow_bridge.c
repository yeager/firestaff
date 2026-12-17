#include "theron_v1_scene_direction_flow.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_track02.h"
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
    TheronV1SceneDirectionFlow flow;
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
    const uint8_t mpr[]={0xff,0xf8,0x68,0,0,0,0x6b,0};
    memcpy(c->mpr,mpr,sizeof mpr);
    TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)(held<<4));
    assert(theron_v1_scene_live_irq_pad(&c->irq,reads.first,reads.second)==
        THERON_LIVE_IRQ_CALL_D26B);
}

static void check(const TheronV1SceneDirectionFlowSource *src,unsigned held,
    uint8_t x,uint8_t y,unsigned pending,unsigned *calls,unsigned *posts)
{
    Case c; setup(&c,held,x,y,pending);
    c.page[(src->sub312.jp?0x17f4u:0x1802u)+5u]=1;
    TheronV1SceneDirectionFlowRoute r=theron_v1_scene_direction_flow_begin_with_bridge(
        src,&c.irq,&c.state,&c.flow,0x68,c.mpr,false,true,c.page,sizeof c.page,&c.count);
    unsigned steps=0;
    while (r==THERON_DIRECTION_FLOW_CALL_D4EC || r==THERON_DIRECTION_FLOW_CALL_D588 ||
           r==THERON_DIRECTION_FLOW_CALL_SEARCH || r==THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH ||
           r==THERON_DIRECTION_FLOW_POST_LOOKUP || r==THERON_DIRECTION_FLOW_POST_RECHECK) {
        assert(++steps<=12 && c.flow.refresh.display==&c.flow.display);
        assert(theron_v1_scene_direction_flow_after_check(src,&c.irq,&c.state,&c.flow,
            0,false,true,c.page,8191,&c.count)==THERON_DIRECTION_FLOW_INVALID);
        if (r==THERON_DIRECTION_FLOW_CALL_D4EC) {
            ++*calls;
            c.pad.input_28b8=(held&1u)?0x20:1;
            c.state.bridge_ram.c8=5;
            /* Controlled external return. The callback owns these RAM
             * writes and the supplied CPU flags. */
            r=theron_v1_scene_direction_flow_after_check(src,&c.irq,&c.state,&c.flow,
                0,false,true,c.page,sizeof c.page,&c.count);
        } else if (r==THERON_DIRECTION_FLOW_CALL_D588) {
            r=theron_v1_scene_direction_flow_after_special(src,&c.irq,&c.state,&c.flow,
                0x0d,c.page,sizeof c.page,&c.count);
        } else if (r==THERON_DIRECTION_FLOW_CALL_SEARCH ||
                   r==THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH) {
            r=theron_v1_scene_direction_flow_after_search(src,&c.irq,&c.state,&c.flow,
                0,true,c.page,sizeof c.page,&c.count);
        } else {
            /* The test owns the complete post-search source call. */
            ++*posts;
            uint8_t prior=c.count;
            bool changed=c.page[(src->sub312.jp?0x17f4u:0x1802u)+c.flow.refresh.prior_mode]
                !=c.page[(src->sub312.jp?0x17f4u:0x1802u)+c.pad.mode_290d];
            r=theron_v1_scene_direction_flow_after_post(src,&c.irq,&c.state,&c.flow,
                c.page,sizeof c.page,&c.count);
            if (r==THERON_DIRECTION_FLOW_DONE || r==THERON_DIRECTION_FLOW_CONTINUE_CCBE)
                assert(c.count==(uint8_t)(prior+changed));
        }
    }
    assert(r==THERON_DIRECTION_FLOW_DONE || r==THERON_DIRECTION_FLOW_CONTINUE_CCBE);
    assert(!c.flow.stage && !c.flow.source && !c.flow.irq && !c.flow.state);
    assert(theron_v1_scene_direction_flow_after_post(src,&c.irq,&c.state,&c.flow,
        c.page,sizeof c.page,&c.count)==THERON_DIRECTION_FLOW_INVALID);
}

int main(int argc,char **argv)
{
    if (argc!=3) return 77;
    FILE *f=fopen(argv[1],"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneDirectionFlowSource src={0};
    assert(theron_v1_scene_direction_flow_read_with_bridge(raw,(size_t)len,argv[2],&src));
    raw[0]^=1;
    assert(!theron_v1_scene_direction_flow_read_with_bridge(raw,(size_t)len,argv[2],&src));
    free(raw);
    const uint8_t xs[]={0,0x51,0xff},ys[]={0,0xde,0xff};
    unsigned calls=0,posts=0;
    for (unsigned held=0;held<16;held++) for (unsigned x=0;x<3;x++)
    for (unsigned y=0;y<3;y++) for (unsigned p=0;p<2;p++)
        check(&src,held,xs[x],ys[y],p,&calls,&posts);
    assert(calls && posts);
    printf("PASS: source-authenticated direction flow bridge, checks=%u post=%u\n",calls,posts);
    return 0;
}
