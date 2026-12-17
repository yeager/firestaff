#include "theron_v1_scene_direction_display.h"
#include "theron_v1_track02.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_scene_direction_sub312.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void integrated(const TheronV1SceneDirectionQueueSource *queue,
    const TheronV1SceneDirectionDisplaySource *display,
    const TheronV1SceneDirectionSub312Source *sub)
{
    unsigned calls=0;
    for (unsigned held=0;held<16;++held) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        sprites.x_low[0]=0x20; sprites.y_low[0]=0xde;
        TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)(held<<4));
        assert(theron_v1_scene_live_irq_pad(&irq,reads.first,reads.second)==
            THERON_LIVE_IRQ_CALL_D26B);
        TheronV1SceneDirectionZeroState state={0};
        TheronV1SceneDirectionZeroContinuation parent={0};
        uint8_t mpr[8]={0xff,0xf8,0x68,0,0,0,0x6b,0};
        TheronV1SceneDirectionZeroRoute route=theron_v1_scene_direction_queue_d26b_zero_begin(
            queue,&irq,&state,&parent,0x68,mpr,false);
        assert(route!=THERON_DIRECTION_ZERO_INVALID);
        if (route==THERON_DIRECTION_ZERO_CALL_D5C1) {
            TheronV1SceneDirectionDisplayContinuation call={0};
            TheronV1SceneDirectionDisplayRoute r=theron_v1_scene_direction_display_begin(
                display,&irq,&state,&parent,&call);
            unsigned n=0;
            while (r==THERON_DIRECTION_DISPLAY_CALL_D2F9) {
                TheronV1SceneDirectionRefresh refresh={0};
                uint8_t page[8192]={0},count=0;
                assert(++n<=2);
                assert(theron_v1_scene_direction_refresh_begin(display,&irq,&call,&refresh));
                TheronV1SceneDirectionSub312State substate={.queue_a_2e02=1};
                TheronV1SceneDirectionSub312Continuation subcall={0};
                assert(theron_v1_scene_direction_sub312_begin(sub,&irq,&substate,&subcall)==
                    THERON_SUB312_RETURN);
                assert(theron_v1_scene_direction_refresh_finish(display,&irq,&call,
                    &refresh,page,sizeof page,&count));
                r=theron_v1_scene_direction_display_resume(display,&irq,&state,&parent,&call);
            }
            assert(r==THERON_DIRECTION_DISPLAY_DONE);
            ++calls;
        }
        TheronV1ScenePendingInput pending={0};
        TheronV1SceneCc88Queue commands={.write_2909=1,.base_00=0x68};
        TheronV1SceneCcbeEntry entry={0};
        assert(theron_v1_scene_direction_queue_zero_finish(queue,&irq,&state,&parent,
            &pending,&commands,true,&entry)!=THERON_DIRECTION_QUEUE_INVALID);
        assert(!parent.irq && !parent.stage);
    }
    assert(calls);
}

static void check(const char *path,const char *md5,bool jp)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneDirectionDisplaySource src={0};
    assert(theron_v1_scene_direction_display_read(raw,(size_t)len,md5,&src));
    assert(src.ready && src.jp==jp);
    TheronV1SceneDirectionQueueSource queue={0};
    assert(theron_v1_scene_direction_queue_read(raw,(size_t)len,md5,&queue));
    TheronV1SceneDirectionSub312Source sub={0};
    assert(theron_v1_scene_direction_sub312_read(raw,(size_t)len,md5,&sub));
    integrated(&queue,&src,&sub);
    raw[0]^=1;
    assert(!theron_v1_scene_direction_display_read(raw,(size_t)len,md5,&src));
    free(raw);
    for (unsigned y=0;y<256;y++) for (unsigned x=0;x<256;x++)
    for (unsigned mode=0;mode<2;mode++) {
        TheronV1SceneJoypadIrq pad={.input_28b8=0xff,.mode_290d=(uint8_t)mode};
        TheronV1SceneSpriteIrq sprites={0};
        sprites.x_low[0]=(uint8_t)x;
        sprites.y_low[0]=(uint8_t)(2u*y);
        sprites.flags[0]=(uint8_t)(0x80u|(y>>7u));
        TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&sprites};
        TheronV1SceneDirectionZeroContinuation parent={&irq,1};
        TheronV1SceneDirectionDisplayContinuation call={0};
        TheronV1SceneDirectionZeroState s={.last_dirs_2912=0x44};
        TheronV1SceneDirectionDisplayRoute r=theron_v1_scene_direction_display_begin(
            &src,&irq,&s,&parent,&call);
        bool yclip=y>=0x6f && y<0xd0;
        bool xedge=x<0x2e || x>=0xe2;
        if (yclip) {
            assert(r==THERON_DIRECTION_DISPLAY_CALL_D2F9 && call.stage==1);
            assert(sprites.y_low[0]==0xde && sprites.flags[0]==0 &&
                pad.input_28b8==0xa0 && s.last_dirs_2912==0);
            r=theron_v1_scene_direction_display_resume(&src,&irq,&s,&parent,&call);
            if (!mode && xedge) {
                assert(r==THERON_DIRECTION_DISPLAY_CALL_D2F9 && call.stage==2);
                r=theron_v1_scene_direction_display_resume(&src,&irq,&s,&parent,&call);
            }
        } else if (xedge) {
            assert(r==THERON_DIRECTION_DISPLAY_CALL_D2F9 && call.stage==2);
            r=theron_v1_scene_direction_display_resume(&src,&irq,&s,&parent,&call);
        }
        assert(r==THERON_DIRECTION_DISPLAY_DONE && call.stage==3);
        unsigned wantx=yclip && mode?x:xedge?0x2e:x>=0xb6?0xb6:x;
        assert(sprites.x_low[0]==wantx);
        assert(sprites.y_low[0]==(yclip?0xde:y>=0xd0?0:(uint8_t)(2u*y)));
        assert(sprites.flags[0]==(yclip || y>=0xd0?0:(0x80u|(y>>7u))));
        assert(pad.input_28b8==(yclip?0xa0:0xff));
        assert(s.last_dirs_2912==(yclip || xedge?0:0x44));
        assert(theron_v1_scene_direction_display_begin(&src,&irq,&s,&parent,&call)==
            THERON_DIRECTION_DISPLAY_INVALID);
        assert(theron_v1_scene_direction_display_resume(&src,&irq,&s,&parent,&call)==
            THERON_DIRECTION_DISPLAY_INVALID);
    }
    /* D2F9 may change the live mode and sprite before returning. */
    TheronV1SceneJoypadIrq pad={.input_28b8=0x10};
    TheronV1SceneSpriteIrq sprites={0};
    sprites.y_low[0]=0xde; sprites.x_low[0]=0;
    TheronV1SceneLiveIrq irq={.pad=&pad,.sprites=&sprites};
    TheronV1SceneDirectionZeroContinuation parent={&irq,1};
    TheronV1SceneDirectionDisplayContinuation call={0};
    TheronV1SceneDirectionZeroState s={0};
    assert(theron_v1_scene_direction_display_begin(&src,&irq,&s,&parent,&call)==
        THERON_DIRECTION_DISPLAY_CALL_D2F9);
    uint8_t page[8192]={0}, count=255;
    size_t table=jp?0x17f4u:0x1802u;
    TheronV1SceneDirectionRefresh refresh={0};
    assert(theron_v1_scene_direction_refresh_begin(&src,&irq,&call,&refresh));
    assert(!theron_v1_scene_direction_refresh_begin(&src,&irq,&call,&refresh));
    pad.mode_290d=1;
    page[table+1]=1;
    sprites.gate_2922=255;
    assert(!theron_v1_scene_direction_refresh_finish(&src,&irq,&call,&refresh,
        page,8191,&count));
    assert(theron_v1_scene_direction_refresh_finish(&src,&irq,&call,&refresh,
        page,sizeof page,&count));
    assert(sprites.gate_2922==0 && count==0 && !refresh.display);
    assert(!theron_v1_scene_direction_refresh_finish(&src,&irq,&call,&refresh,
        page,sizeof page,&count));
    pad.mode_290d=1; sprites.x_low[0]=0xff;
    assert(theron_v1_scene_direction_display_resume(&src,&irq,&s,&parent,&call)==
        THERON_DIRECTION_DISPLAY_DONE && sprites.x_low[0]==0xff);
}
int main(int argc,char **argv)
{
    if (argc!=9) return 77;
    for (int i=1;i<9;i+=2) check(argv[i],argv[i+1],i<5);
    puts("PASS: authentic regional D5C1 display continuation");
    return 0;
}
