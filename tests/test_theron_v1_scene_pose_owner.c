#include "theron_v1_scene_pose_owner.h"
#include "theron_v1_track02.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { uint8_t bytes[8192]; unsigned calls; bool fail; } Bank;
static bool view(void *ctx,uint8_t bank,TheronV1SceneGroundBank *out)
{
    Bank *b=ctx;
    ++b->calls;
    if (b->fail || bank!=0x74u) return false;
    *out=(TheronV1SceneGroundBank){bank,b->bytes,sizeof b->bytes};
    return true;
}
static void read_user(const uint8_t *media,size_t size,bool raw,bool jp,size_t offset,
    uint8_t *out,size_t count)
{
    while (count--) {
        size_t at=raw ? (offset/2048u)*2352u+16u+offset%2048u :
                         offset-((jp?224u:225u)*2048u);
        assert(at<size);
        *out++=media[at]; ++offset;
    }
}
static void check(const char *path,const char *md5,bool jp,bool raw)
{
    FILE *f=fopen(path,"rb"); assert(f && !fseek(f,0,SEEK_END));
    long length=ftell(f); assert(length>0 && !fseek(f,0,SEEK_SET));
    uint8_t *media=malloc((size_t)length); assert(media);
    assert(fread(media,1,(size_t)length,f)==(size_t)length); fclose(f);
    TheronV1ScenePoseOwnerSource source;
    assert(theron_v1_scene_pose_owner_read(media,(size_t)length,md5,&source));
    assert(source.jp==jp);
    assert(!theron_v1_scene_pose_owner_read(media,16u,md5,&source));
    Bank *b=calloc(1,sizeof *b); assert(b);
    read_user(media,(size_t)length,raw,jp,(jp?0x81800u:0x82000u)+12u*8192u,
              b->bytes,sizeof b->bytes);
    const uint16_t starts_jp[]={0x753b,0x75b7,0x774f,0x7793};
    const uint16_t starts_us[]={0x750f,0x758b,0x7723,0x7767};
    const unsigned strides[]={4,6,4,8}, counts[]={31,68,17,0};
    for (unsigned type=0;type<4u;++type) for (unsigned i=0;i<(type==3u?(jp?269u:275u):counts[type]);++i) {
        uint16_t handle=(uint16_t)((type<<10u)|i);
        TheronV1SceneRecordPoseState before={0}, repeated;
        TheronV1ScenePoseSelection selected;
        assert(theron_v1_scene_pose_select(&source,0x68,handle,&before,view,b,&selected));
        unsigned ptr=(jp?starts_jp[type]:starts_us[type])+strides[type]*i;
        const uint8_t *record=b->bytes+ptr-0x6000u;
        assert(selected.handle_0036==handle && selected.pointer_003a==ptr &&
               selected.mpr3==0x74u);
        assert(selected.pose.x_00b4==(record[2]&31u));
        assert(selected.pose.y_00b5==((record[2]>>5u)|((record[3]&3u)<<3u)));
        assert(selected.pose.value_00b0==record[5]);
        before=selected.pose;
        TheronV1ScenePoseSelection again;
        assert(theron_v1_scene_pose_select(&source,0x68,handle,&before,view,b,&again));
        repeated=again.pose;
        assert(repeated.repeat_00a6==(uint8_t)(before.repeat_00a6+1u));
        TheronV1ScenePartyFields party;
        assert(theron_v1_scene_pose_party_store(&source,&selected.pose,0xff,&party));
        assert(party.x_27ee==selected.pose.x_00b4 && party.y_27ef==selected.pose.y_00b5 &&
               party.value_27f0==selected.pose.value_00b0 && party.type_27f1==3u);
        if (type==1u && i==0u) {
            assert(selected.pose.x_00b4==2u && selected.pose.y_00b5==3u &&
                   selected.pose.value_00b0==0u);
        }
    }
    TheronV1SceneRecordPoseState before={0};
    TheronV1ScenePoseSelection sentinel, result;
    memset(&sentinel,0xa5,sizeof sentinel); result=sentinel;
    assert(!theron_v1_scene_pose_select(&source,0x68,0x1000,&before,view,b,&result));
    assert(!memcmp(&sentinel,&result,sizeof result));
    b->fail=true;
    assert(!theron_v1_scene_pose_select(&source,0x68,0x0400,&before,view,b,&result));
    assert(!memcmp(&sentinel,&result,sizeof result));
    for (unsigned high=0;high<256u;++high) {
        TheronV1ScenePartyFields party;
        assert(theron_v1_scene_pose_party_store(&source,&before,(uint8_t)high,&party));
        assert(party.type_27f1==high/64u);
    }
    free(b); free(media);
}
int main(void)
{
    static const struct { const char *env,*md5; bool jp,raw; } variants[]={
        {"FIRESTAFF_THERON_TRACK02_JP_RAW",THERON_TRACK02_MD5_JP_BIN,true,true},
        {"FIRESTAFF_THERON_TRACK02_JP_ISO",THERON_TRACK02_MD5_JP_ISO,true,false},
        {"FIRESTAFF_THERON_TRACK02_US_RAW",THERON_TRACK02_MD5_US_BIN,false,true},
        {"FIRESTAFF_THERON_TRACK02_US_ISO",THERON_TRACK02_MD5_US_ISO,false,false}
    };
    bool ran=false;
    for (size_t i=0;i<sizeof variants/sizeof variants[0];++i) {
        const char *path=getenv(variants[i].env);
        if (!path) continue;
        check(path,variants[i].md5,variants[i].jp,variants[i].raw);
        ran=true;
    }
    if (!ran) return 77;
    puts("PASS: authentic regional live descriptor selection and party stores");
    return 0;
}
