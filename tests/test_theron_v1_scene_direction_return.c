#include "theron_v1_scene_direction_return.h"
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
    TheronV1SceneDirectionReturnSource source;
    assert(theron_v1_scene_direction_return_read(track,(size_t)length,md5,&source));
    free(track);
    unsigned cc4d=0,done=0;
    for (unsigned input=0;input<256;++input) for (unsigned gate=0;gate<2;++gate)
    for (unsigned partial=0;partial<2;++partial) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        assert(theron_v1_scene_live_irq_pad(&irq,15,15)==THERON_LIVE_IRQ_CALL_D26B);
        pad.input_28b8=(uint8_t)input;
        pad.last_291d=0x04; pad.repeat_290c=0; pad.gate_2e06=(uint8_t)gate;
        sprites.partial_2927=partial?255:0;
        TheronV1SceneInputDispatchState state={.gate={.mode_290d=1,
            .repeat_2920=7},.c7=0x12,.c9=0x34,.cb=0x56,.sprite_y_2e3a=0x40};
        TheronV1SceneDirectionSprite sprite={0x11,0x40,0x81,0x33,0x71};
        TheronV1SceneJoypadIrq ep=pad;
        TheronV1SceneSpriteIrq es=sprites;
        TheronV1SceneLiveIrq expected=irq;
        expected.pad=&ep; expected.sprites=&es;
        ++es.partial_2927;
        es.x_low[0]=sprite.sprite_x_2e7a;
        es.y_low[0]=sprite.sprite_y_2e3a;
        es.flags[0]=sprite.sprite_flags_2eba;
        ep.mode_290d=state.gate.mode_290d; ep.byte_2920=state.gate.repeat_2920;
        ep.zp_c7=state.c7; ep.zp_c9=state.c9; ep.zp_cb=state.cb; ep.zp_cd=sprite.zp_cd;
        TheronV1SceneLiveIrqResult expected_route=theron_v1_scene_live_irq_after_d26b(&expected);
        assert(expected_route==THERON_LIVE_IRQ_CALL_CC4D ||
            expected_route==THERON_LIVE_IRQ_DONE);
        TheronV1SceneLiveIrq bad=irq; bad.stage=0;
        TheronV1SceneJoypadIrq saved_pad=pad;
        TheronV1SceneSpriteIrq saved_sprites=sprites;
        assert(theron_v1_scene_direction_return_irq(&source,&bad,&state,&sprite)==
            THERON_LIVE_IRQ_INVALID);
        assert(!memcmp(&pad,&saved_pad,sizeof pad) &&
            !memcmp(&sprites,&saved_sprites,sizeof sprites));
        TheronV1SceneLiveIrqResult result=theron_v1_scene_direction_return_irq(
            &source,&irq,&state,&sprite);
        assert(result==expected_route && !memcmp(&pad,&ep,sizeof pad) &&
            !memcmp(&sprites,&es,sizeof sprites));
        if (result==THERON_LIVE_IRQ_CALL_CC4D) {
            ++cc4d;
            assert(irq.pad==&pad && irq.sprites==&sprites);
            assert(theron_v1_scene_live_irq_after_cc4d(&irq)==THERON_LIVE_IRQ_DONE);
        } else {
            ++done;
            assert(!irq.stage && !irq.pad && !irq.sprites);
        }
    }
    assert(cc4d && done);
    printf("PASS: %s source return to IRQ cc4d=%u done=%u\n",kind,cc4d,done);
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
