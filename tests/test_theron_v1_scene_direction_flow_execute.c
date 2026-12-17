#include "theron_v1_scene_direction_flow_execute.h"
#include "theron_v1_host_pad_adapter.h"
#include "theron_v1_track02.h"
#include "theron_v1_scene_media_internal.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check(const char *path,const char *md5)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long len=ftell(f); assert(len>0 && !fseek(f,0,SEEK_SET));
    uint8_t *raw=malloc((size_t)len); assert(raw && fread(raw,1,(size_t)len,f)==(size_t)len);
    fclose(f);
    TheronV1SceneDirectionFlowSource flow_src={0};
    TheronV1SceneDirectionExecuteSource src={0};
    assert(theron_v1_scene_direction_flow_read_with_bridge(raw,(size_t)len,md5,&flow_src));
    assert(theron_v1_scene_direction_execute_read(raw,(size_t)len,md5,&src));
    uint8_t bank[8192];
    size_t off=(src.jp?0x81800u:0x82000u)+3u*8192u;
    assert(scene_media_copy_user(raw,(size_t)len,md5,off,bank,sizeof bank));
    free(raw);
    for (unsigned x=0;x<256;x++) {
        TheronV1SceneSpecial18Result result={0};
        assert(theron_v1_scene_direction_special18(&src,src.special18,sizeof src.special18,
            (uint8_t)x,&result));
        uint8_t want=x==255?255:x<0x3d?0x0d:x<0x4f?0x0e:x<0x62?0x0f:
            x<0x76?0x10:x<0x88?0x11:0x12;
        uint8_t index=x==255?0x18:x<0x3d?0x18:x<0x4f?0x16:x<0x62?0x14:
            x<0x76?0x12:x<0x88?0x10:0x0e;
        assert(result.a==want && result.x==index && !result.n &&
            result.z==(x==255) && result.c==(x==255));
    }
    uint8_t altered[26];
    for (unsigned i=0;i<sizeof altered;i++) {
        for (unsigned j=0;j<sizeof altered;j++) altered[j]=src.special18[j];
        altered[i]^=1;
        TheronV1SceneSpecial18Result result={.a=0x44};
        assert(!theron_v1_scene_direction_special18(&src,altered,sizeof altered,0,&result));
        assert(result.a==0x44);
    }
    bool special_done=false;
    unsigned checks=0,steps=0,searches=0,pointers=0;
    for (unsigned held=0;held<16;held++) for (unsigned y=0;y<16;y++)
    for (unsigned x=0;x<16;x++) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        TheronV1SceneDirectionFlowState state={0};
        TheronV1SceneDirectionFlow flow={0};
        TheronV1SceneSearchState search={0};
        TheronV1SceneDirectionExecuteSearch token={0};
        uint8_t mpr[]={0xff,0xf8,0x68,0,0,0,0x6b,0},page[8192]={0},count=0,c6=0x99;
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        sprites.x_low[0]=(uint8_t)(x*16u); sprites.y_low[0]=(uint8_t)(y*16u);
        state.queue.write_2909=1; state.queue.base_00=0x68;
        TheronV1PadReads reads=theron_v1_host_pad_reads((uint8_t)(held<<4));
        assert(theron_v1_scene_live_irq_pad(&irq,reads.first,reads.second)==
            THERON_LIVE_IRQ_CALL_D26B);
        TheronV1SceneDirectionFlowRoute r=theron_v1_scene_direction_flow_begin_with_bridge(
            &flow_src,&irq,&state,&flow,0x68,mpr,false,true,page,sizeof page,&count);
        TheronV1SceneDirectionExecuteInputs in={bank,src.fallback.special.table,
            sizeof bank,sizeof src.fallback.special.table,2,0,&c6};
        if (!special_done && r==THERON_DIRECTION_FLOW_CALL_D4EC) {
            /* Controlled external return to the idle branch. */
            pad.input_28b8=1;
            r=theron_v1_scene_direction_execute_check(&src,&flow_src,&irq,&state,
                &flow,&in,page,sizeof page,&count);
            assert(r==THERON_DIRECTION_FLOW_CALL_D4EC);
            state.bridge_ram.db=1; sprites.y_low[0]=0xde;
            r=theron_v1_scene_direction_flow_after_check(&flow_src,&irq,&state,&flow,
                0,false,true,page,sizeof page,&count);
            assert(r==THERON_DIRECTION_FLOW_CALL_D588);
            assert(theron_v1_scene_direction_execute_special(&src,&flow_src,&irq,&state,
                &flow,altered,sizeof altered,page,sizeof page,&count)==THERON_DIRECTION_FLOW_INVALID);
            r=theron_v1_scene_direction_execute_special(&src,&flow_src,&irq,&state,
                &flow,src.special18,sizeof src.special18,page,sizeof page,&count);
            assert(r==THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH);
            assert(pad.mode_290d!=0);
            special_done=true;
            continue;
        }
        for (unsigned limit=0;limit<100;limit++) {
            if (r==THERON_DIRECTION_FLOW_CALL_D4EC) {
                ++checks;
                assert(theron_v1_scene_direction_execute_check(&src,&flow_src,&irq,&state,
                    &flow,&in,page,8191,&count)==THERON_DIRECTION_FLOW_INVALID);
                pad.input_28b8=0x20; /* controlled external pad sample */
                r=theron_v1_scene_direction_execute_check(&src,&flow_src,&irq,&state,
                    &flow,&in,page,sizeof page,&count);
            } else if (r==THERON_DIRECTION_FLOW_CALL_SEARCH ||
                       r==THERON_DIRECTION_FLOW_CALL_TAIL_SEARCH) {
                ++searches;
                assert(theron_v1_scene_direction_execute_search_begin(&src,&flow_src,
                    &irq,&state,&flow,&search,&token));
                TheronV1SceneDirectionExecuteResult result;
                unsigned n=0;
                do {
                    assert(++n<=128); ++steps;
                    result=theron_v1_scene_direction_execute_search_step(&src,&flow_src,
                        &irq,&state,&flow,&search,&token,&in,page,sizeof page,&count,&r);
                    assert(result!=THERON_EXECUTE_INVALID);
                    if (c6!=0x99) {
                        unsigned pointer=(unsigned)c6<<8u | pad.zp_c5;
                        assert(pointer>=0x6000u && pointer<=0x7f00u);
                        ++pointers;
                    }
                } while (result==THERON_EXECUTE_MORE);
                assert(!token.flow && !token.search);
            } else break;
            assert(r!=THERON_DIRECTION_FLOW_INVALID);
        }
        assert(r==THERON_DIRECTION_FLOW_DONE || r==THERON_DIRECTION_FLOW_CONTINUE_CCBE ||
            r==THERON_DIRECTION_FLOW_POST_LOOKUP || r==THERON_DIRECTION_FLOW_POST_RECHECK ||
            r==THERON_DIRECTION_FLOW_CALL_D588);
    }
    assert(special_done && checks && searches && pointers && steps>searches);
    printf("PASS: authentic D4EC/D479 execution checks=%u searches=%u steps=%u\n",
        checks,searches,steps);
}
int main(void)
{
    static const struct { const char *env,*md5; } v[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof v/sizeof v[0];i++) {
        const char *p=getenv(v[i].env);
        if (p) { check(p,v[i].md5); ran=true; }
    }
    return ran?0:77;
}
