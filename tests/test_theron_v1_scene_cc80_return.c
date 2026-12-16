#include "theron_v1_scene_cc80_return.h"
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
    TheronV1SceneCc80Source source;
    assert(theron_v1_scene_cc80_read(track,(size_t)length,md5,&source));
    free(track);
    unsigned done=0,continued=0;
    for (unsigned read=0;read<256;++read)
    for (unsigned write=0;write<256;++write) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_CC4D);
        pad.input_28b8=0x9d;
        pad.zp_cb=2;
        TheronV1ScenePendingInput p={.zp_cb=2,.adjacent_2e07=0x51};
        TheronV1ScenePendingInput original=p;
        TheronV1SceneJoypadIrq original_pad=pad;
        TheronV1SceneSpriteIrq original_sprites=sprites;
        unsigned stage=irq.stage;
        TheronV1ScenePendingInput invalid=p;
        invalid.pending_2e06=1;
        assert(theron_v1_scene_cc80_return(&source,&irq,&invalid,0,0)==THERON_CC80_INVALID);
        assert(invalid.pending_2e06==1 && irq.stage==stage);
        TheronV1SceneCc80Route r=theron_v1_scene_cc80_return(&source,&irq,&p,
            (uint8_t)read,(uint8_t)write);
        assert(!memcmp(&p,&original,sizeof p));
        assert(!memcmp(&sprites,&original_sprites,sizeof sprites));
        if (read==write) {
            ++done;
            assert(r==THERON_CC80_IRQ_DONE && !irq.stage && !irq.pad);
            assert(pad.last_291d==(0x9d & 0x0d));
        } else {
            ++continued;
            assert(r==THERON_CC80_CONTINUE_CC88 && irq.stage==stage && irq.pad==&pad);
            assert(!memcmp(&pad,&original_pad,sizeof pad));
        }
    }
    assert(done==256 && continued==65280);
    printf("PASS: %s CC80 empty=%u continuation=%u\n",kind,done,continued);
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
