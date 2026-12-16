#include "theron_v1_scene_queue_dispatch.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const TheronV1SceneQueueSource *source,unsigned pending,
    bool equal,unsigned cd,unsigned cb,unsigned c7,unsigned c9,unsigned slot,bool binary)
{
    static const uint8_t table[16]={0,3,2,2,5,0,2,0,1,1,0,0,1,0,0,0};
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
        0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_CC4D);
    pad.input_28b8=0x9d; pad.zp_cb=(uint8_t)cb; pad.zp_cd=(uint8_t)cd;
    pad.zp_c7=(uint8_t)c7; pad.zp_c9=(uint8_t)c9; pad.gate_2e06=(uint8_t)pending;
    TheronV1ScenePendingInput p={.zp_cb=(uint8_t)cb,.pending_2e06=(uint8_t)pending};
    TheronV1SceneCc88Queue queue={.read_2908=(uint8_t)(equal?slot:(slot+1)%4),
        .write_2909=(uint8_t)slot,.base_00=0x68,.mpr3=0x51,
        .x_28fc={1,2,3,4},.y_2900={5,6,7,8},.value_2904={9,10,11,12}};
    TheronV1SceneCc88Queue expected=queue;
    TheronV1SceneCcbeEntry entry={0};
    bool special=cb==4 || cb==8;
    bool invalid=!binary && !pending && !equal && cd;
    bool handoff=!binary && !pending && !equal && !cd && special && c7<144 && c9<32;
    if (!invalid && !handoff && !pending && !equal) {
        bool write=cd || special || (cb&1u);
        if (write) {
            expected.value_2904[slot]=(uint8_t)(cd?table[cd>>4]:
                special?(c7<144 && c9<32?7+c7/36:cb==4?0x53:0x54):0x71);
            if (!cd) {
                expected.x_28fc[slot]=(uint8_t)c7;
                expected.y_2900[slot]=(uint8_t)c9;
            } else expected.mpr3=0x6b;
            expected.write_2909=(uint8_t)((slot+1)%4);
        }
    }
    TheronV1SceneQueueRoute result=theron_v1_scene_queue_dispatch(source,&irq,&p,
        &queue,0x71,binary,&entry);
    assert(!memcmp(&queue,&expected,sizeof queue));
    if (invalid) {
        assert(result==THERON_QUEUE_INVALID && irq.pad==&pad);
    } else if (handoff) {
        assert(result==THERON_QUEUE_CONTINUE_CCBE && irq.pad==&pad);
        assert(entry.a==(c7>>2) && entry.x==slot && entry.y==(cb==4?0x53:0x54));
    } else {
        assert(result==THERON_QUEUE_IRQ_DONE && !irq.stage && pad.last_291d==(0x9d&0x0d));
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
    TheronV1SceneQueueSource source;
    assert(theron_v1_scene_queue_read(track,(size_t)length,md5,&source));
    free(track);
    const unsigned cds[]={0,0x10,0xff},cbs[]={0,1,4,8},c7s[]={0,143,144},c9s[]={0,31,32};
    for (unsigned p=0;p<2;++p) for (unsigned eq=0;eq<2;++eq)
    for (unsigned d=0;d<3;++d) for (unsigned b=0;b<4;++b)
    for (unsigned x=0;x<3;++x) for (unsigned y=0;y<3;++y)
    for (unsigned slot=0;slot<4;++slot) for (unsigned binary=0;binary<2;++binary)
        check(&source,p,eq,cds[d],cbs[b],c7s[x],c9s[y],slot,binary!=0);
    printf("PASS: %s queue dispatch branch matrix\n",kind);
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
