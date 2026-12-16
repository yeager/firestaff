#include "theron_v1_scene_cc9e_return.h"
#include "theron_v1_track02.h"
#ifdef NDEBUG
#error This test requires assertions
#endif
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void check(const TheronV1SceneCc9eSource *source,unsigned cb,
    unsigned c7,unsigned c9,unsigned slot)
{
    TheronV1SceneClock clock={0};
    Theron_V1_CddaSequence sequence={0};
    TheronV1SceneSpriteIrq sprites={0};
    TheronV1SceneJoypadIrq pad={0};
    TheronV1SceneLiveIrq irq={0};
    assert(theron_v1_scene_live_irq_begin(&irq,&clock,&sequence,&sprites,&pad,
        0,1,NULL)==THERON_LIVE_IRQ_POLL_PAD);
    assert(theron_v1_scene_live_irq_pad(&irq,15,14)==THERON_LIVE_IRQ_CALL_CC4D);
    pad.input_28b8=0x9d; pad.zp_cb=(uint8_t)cb; pad.zp_cd=0;
    pad.zp_c7=(uint8_t)c7; pad.zp_c9=(uint8_t)c9;
    TheronV1ScenePendingInput p={.zp_cb=(uint8_t)cb};
    TheronV1SceneCc88Queue queue={.read_2908=(uint8_t)((slot+1)%4),
        .write_2909=(uint8_t)slot,.base_00=0x68,.mpr3=0x51,
        .x_28fc={1,2,3,4},.y_2900={5,6,7,8},.value_2904={9,10,11,12}};
    TheronV1SceneCc88Queue expected=queue;
    TheronV1SceneCcbeEntry entry={0};
    bool special=cb==4 || cb==8;
    bool handoff=special && c9<32 && c7<144;
    bool write=!handoff && (special || (cb&1u));
    if (write) {
        expected.value_2904[slot]=(uint8_t)(special?(cb==4?0x53:0x54):0x71);
        expected.x_28fc[slot]=(uint8_t)c7;
        expected.y_2900[slot]=(uint8_t)c9;
        expected.write_2909=(uint8_t)((slot+1)%4);
    }
    TheronV1SceneCc9eRoute result=theron_v1_scene_cc9e_return(
        source,&irq,&p,&queue,0x71,&entry);
    assert(!memcmp(&queue,&expected,sizeof queue));
    if (handoff) {
        assert(result==THERON_CC9E_CONTINUE_CCBE && irq.pad==&pad);
        assert(entry.a==(c7>>2) && entry.x==slot && entry.y==(cb==4?0x53:0x54));
        assert(entry.saved_y==entry.y && entry.negative && !entry.zero && !entry.carry);
    } else {
        assert(result==THERON_CC9E_IRQ_DONE && !irq.stage && pad.last_291d==(0x9d&0x0d));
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
    TheronV1SceneCc9eSource source;
    assert(theron_v1_scene_cc9e_read(track,(size_t)length,md5,&source));
    free(track);
    for (unsigned c7=0;c7<256;++c7) for (unsigned c9=0;c9<256;++c9) {
        check(&source,4,c7,c9,(c7+c9)%4);
        check(&source,8,c7,c9,(c7+c9)%4);
    }
    for (unsigned cb=0;cb<256;++cb) if (cb!=4 && cb!=8)
        for (unsigned slot=0;slot<4;++slot) check(&source,cb,0x72,0x34,slot);
    printf("PASS: %s CC9E bounds and selector routes\n",kind);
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
