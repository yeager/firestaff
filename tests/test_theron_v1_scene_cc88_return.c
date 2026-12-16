#include "theron_v1_scene_cc88_return.h"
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
    static const uint8_t expected_table[16]={0,3,2,2,5,0,2,0,1,1,0,0,1,0,0,0};
    FILE *f=fopen(path,"rb");
    if (!f) return 77;
    assert(!fseek(f,0,SEEK_END));
    long length=ftell(f);
    assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *track=malloc((size_t)length);
    assert(track && fread(track,1,(size_t)length,f)==(size_t)length);
    fclose(f);
    TheronV1SceneCc88Source source;
    assert(theron_v1_scene_cc88_read(track,(size_t)length,md5,&source));
    assert(!memcmp(source.table,expected_table,sizeof expected_table));
    free(track);
    unsigned done=0,continued=0;
    for (unsigned cd=0;cd<256;++cd) for (unsigned slot=0;slot<4;++slot) {
        TheronV1SceneClock clock={0};
        Theron_V1_CddaSequence sequence={0};
        TheronV1SceneSpriteIrq sprites={0};
        TheronV1SceneJoypadIrq pad={0};
        TheronV1SceneLiveIrq irq={0};
        assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
            0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
        assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_CC4D);
        pad.input_28b8=0x9d;
        pad.zp_cb=0; pad.zp_cd=(uint8_t)cd; pad.zp_c7=0x83; pad.zp_c9=0x47;
        TheronV1ScenePendingInput p={0};
        TheronV1SceneCc88Queue queue={.read_2908=(uint8_t)((slot+1)%4),
            .write_2909=(uint8_t)slot,.base_00=0x68,.mpr3=0x51,
            .x_28fc={1,2,3,4},.y_2900={5,6,7,8}};
        TheronV1SceneCc88Queue expected=queue;
        if (cd) {
            expected.mpr3=0x6b;
            expected.value_2904[slot]=expected_table[cd>>4];
            expected.write_2909=(uint8_t)((slot+1)%4);
            TheronV1SceneCc88Queue bad=queue;
            bad.base_00=0;
            assert(theron_v1_scene_cc88_return(&source,&irq,&p,&bad)==THERON_CC88_INVALID);
            assert(bad.base_00==0 && irq.pad==&pad);
        }
        TheronV1SceneCc88Queue bad=queue;
        bad.write_2909=4;
        assert(theron_v1_scene_cc88_return(&source,&irq,&p,&bad)==THERON_CC88_INVALID);
        TheronV1SceneCc88Route r=theron_v1_scene_cc88_return(&source,&irq,&p,&queue);
        assert(!memcmp(&queue,&expected,sizeof queue));
        if (cd) {
            ++done;
            assert(r==THERON_CC88_IRQ_DONE && !irq.stage && pad.last_291d==(0x9d&0x0d));
        } else {
            ++continued;
            assert(r==THERON_CC88_CONTINUE_CC9E && irq.pad==&pad);
        }
    }
    assert(done==1020 && continued==4);
    printf("PASS: %s CC88 done=%u continuation=%u\n",kind,done,continued);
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
